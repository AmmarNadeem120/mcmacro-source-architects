package mcmacro;

import com.mojang.authlib.yggdrasil.YggdrasilAuthenticationService;
import java.io.BufferedWriter;
import java.io.File;
import java.io.IOException;
import java.net.Proxy;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import net.minecraft.SharedConstants;
import net.minecraft.core.BlockPos;
import net.minecraft.core.Holder;
import net.minecraft.core.QuartPos;
import net.minecraft.core.Registry;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.registries.Registries;
import net.minecraft.server.Bootstrap;
import net.minecraft.server.Services;
import net.minecraft.server.WorldStem;
import net.minecraft.server.dedicated.DedicatedServerSettings;
import net.minecraft.server.packs.repository.PackRepository;
import net.minecraft.server.packs.repository.ServerPacksSource;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.LevelHeightAccessor;
import net.minecraft.world.level.biome.Biome;
import net.minecraft.world.level.chunk.ChunkGenerator;
import net.minecraft.world.level.chunk.ChunkGeneratorStructureState;
import net.minecraft.world.level.dimension.LevelStem;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.levelgen.RandomState;
import net.minecraft.world.level.levelgen.structure.BuiltinStructures;
import net.minecraft.world.level.levelgen.structure.Structure;
import net.minecraft.world.level.levelgen.structure.placement.RandomSpreadStructurePlacement;
import net.minecraft.world.level.levelgen.structure.placement.StructurePlacement;
import net.minecraft.world.level.storage.LevelStorageSource;

public final class MCMacroSeedManifestExporter {
    private static final int DEFAULT_RADIUS_BLOCKS = 64000;
    private static final int DEFAULT_NEAR_RADIUS_BLOCKS = 2048;
    private static final int DEFAULT_MID_RADIUS_BLOCKS = 8192;
    private static final int DEFAULT_NEAR_NODE_SPAN_BLOCKS = 256;
    private static final int DEFAULT_NODE_SPAN_BLOCKS = 1000;
    private static final int DEFAULT_OUTER_NODE_SPAN_BLOCKS = 4000;
    private static final int C_MACRO_GRID_CENTER = 96;

    private MCMacroSeedManifestExporter() {
    }

    public static void main(String[] args) throws Exception {
        Options options = Options.parse(args);
        if (options.help) {
            Options.printUsage();
            return;
        }

        Files.createDirectories(MCMacroStrongholdPortalDirectScanner.parentOrCurrent(options.out));
        Files.createDirectories(options.runDir);

        SharedConstants.tryDetectVersion();
        Bootstrap.bootStrap();
        Bootstrap.validate();

        Path bootstrapRunDir = options.runDir.resolve("manifest_world");
        Files.createDirectories(bootstrapRunDir);
        MCMacroStrongholdPortalDirectScanner.writeServerFiles(options.seed, bootstrapRunDir, "mcmacro_seed_manifest");
        DedicatedServerSettings settings = new DedicatedServerSettings(bootstrapRunDir.resolve("server.properties"));
        settings.forceSave();
        Services services = Services.create(new YggdrasilAuthenticationService(Proxy.NO_PROXY), new File("."));
        LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(bootstrapRunDir);
        try (LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess("mcmacro_seed_manifest")) {
            PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
            try (WorldStem worldStem = MCMacroStrongholdPortalDirectScanner.loadWorldStem(settings.getProperties(), packRepository)) {
                RegistryAccess.Frozen registryAccess = worldStem.registries().compositeAccess();
                exportManifest(options, registryAccess);
            }
        }
    }

    private static void exportManifest(Options options, RegistryAccess.Frozen registryAccess) throws IOException {
        MCMacroStrongholdPortalDirectScanner.PortalCandidate portal =
            MCMacroStrongholdPortalDirectScanner.findFirstTwelveEyePortal(options.seed, registryAccess);
        if (portal == null) {
            throw new IOException("Seed " + options.seed + " does not have a 12-eye portal in its first stronghold");
        }

        Registry<LevelStem> stems = registryAccess.lookupOrThrow(Registries.LEVEL_STEM);
        LevelStem overworld = stems.getOrThrow(LevelStem.OVERWORLD).value();
        ChunkGenerator generator = overworld.generator();
        RandomState randomState = MCMacroStrongholdPortalDirectScanner.randomStateFor(options.seed, registryAccess, generator);
        ChunkGeneratorStructureState structureState =
            generator.createState(registryAccess.lookupOrThrow(Registries.STRUCTURE_SET), randomState, options.seed);

        try (BufferedWriter writer = Files.newBufferedWriter(
            options.out,
            StandardOpenOption.CREATE,
            StandardOpenOption.TRUNCATE_EXISTING
        )) {
            BlockPos center = portal.center();
            List<ManifestNode> nodes = buildNodes(options, generator, randomState, center);
            int portalNode = nodeFor(nodes, center.getX(), center.getZ());

            writer.write("{\"kind\":\"mcmacro_seed_manifest_header\""
                + ",\"version\":2"
                + ",\"minecraft\":\"1.21.4\""
                + ",\"seed\":" + options.seed
                + ",\"radius_blocks\":" + options.radiusBlocks
                + ",\"near_radius_blocks\":" + options.nearRadiusBlocks
                + ",\"mid_radius_blocks\":" + options.midRadiusBlocks
                + ",\"near_node_span_blocks\":" + options.nearNodeSpanBlocks
                + ",\"node_span_blocks\":" + options.nodeSpanBlocks
                + ",\"outer_node_span_blocks\":" + options.outerNodeSpanBlocks
                + ",\"far_world_nodes\":8"
                + ",\"structure_truth\":\"vanilla_random_spread_placement_plus_surface_biome_filter\""
                + "}\n");
            writer.write("{\"kind\":\"portal\""
                + ",\"stronghold_index\":0"
                + ",\"node\":" + portalNode
                + ",\"chunk_x\":" + portal.startChunk().x
                + ",\"chunk_z\":" + portal.startChunk().z
                + ",\"x\":" + center.getX()
                + ",\"y\":" + center.getY()
                + ",\"z\":" + center.getZ()
                + ",\"eyes\":12"
                + ",\"frames\":12"
                + "}\n");

            writeNodes(writer, nodes);
            writeStructures(writer, options, nodes, registryAccess, generator, randomState, structureState, center, BuiltinStructures.PILLAGER_OUTPOST, "pillager_outpost", 3);
            writeStructures(writer, options, nodes, registryAccess, generator, randomState, structureState, center, BuiltinStructures.WOODLAND_MANSION, "woodland_mansion", 2);
        }

        System.out.printf("wrote MCMacro seed manifest for seed %,d centered on first 12-eye portal at %,d %,d %,d to %s%n",
            options.seed, portal.center().getX(), portal.center().getY(), portal.center().getZ(), options.out);
    }

    private static List<ManifestNode> buildNodes(
        Options options,
        ChunkGenerator generator,
        RandomState randomState,
        BlockPos portalCenter
    ) {
        ArrayList<ManifestNode> nodes = new ArrayList<>();
        HashSet<Long> occupiedCenters = new HashSet<>();
        addNodeRing(nodes, occupiedCenters, options, generator, randomState, portalCenter,
            options.nearRadiusBlocks, 0, options.nearNodeSpanBlocks, "near");
        addNodeRing(nodes, occupiedCenters, options, generator, randomState, portalCenter,
            options.midRadiusBlocks, options.nearRadiusBlocks, options.nodeSpanBlocks, "mid");
        addNodeRing(nodes, occupiedCenters, options, generator, randomState, portalCenter,
            options.radiusBlocks, options.midRadiusBlocks, options.outerNodeSpanBlocks, "outer");
        return nodes;
    }

    private static void addNodeRing(
        ArrayList<ManifestNode> nodes,
        HashSet<Long> occupiedCenters,
        Options options,
        ChunkGenerator generator,
        RandomState randomState,
        BlockPos portalCenter,
        int outerRadius,
        int innerRadius,
        int span,
        String resolution
    ) {
        int half = Math.max(1, (int)Math.ceil((double)outerRadius / (double)span));
        for (int gz = -half; gz <= half; ++gz) {
            for (int gx = -half; gx <= half; ++gx) {
                int dx = gx * span;
                int dz = gz * span;
                int cheb = Math.max(Math.abs(dx), Math.abs(dz));
                if (cheb > outerRadius || (innerRadius > 0 && cheb <= innerRadius)) {
                    continue;
                }
                int x = portalCenter.getX() + dx;
                int z = portalCenter.getZ() + dz;
                long key = (((long)Math.floorDiv(x, 16)) << 32) ^ (Math.floorDiv(z, 16) & 0xffffffffL);
                if (!occupiedCenters.add(key)) {
                    continue;
                }
                SurfaceBiome sample = sampleSurfaceBiome(generator, randomState, x, z);
                int cNode = nodes.size();
                if (cNode >= 192 * 192) {
                    throw new IllegalStateException("too many MCMacro manifest nodes for the C graph");
                }
                nodes.add(new ManifestNode(cNode, gx, gz, x, z, sample.y, sample.biome, macroBiome(sample.biome), span, resolution));
            }
        }
    }

    private static void writeNodes(BufferedWriter writer, List<ManifestNode> nodes) throws IOException {
        for (ManifestNode node : nodes) {
            writer.write("{\"kind\":\"node\""
                    + ",\"id\":" + node.id()
                    + ",\"grid_x\":" + node.gridX()
                    + ",\"grid_z\":" + node.gridZ()
                    + ",\"x\":" + node.x()
                    + ",\"z\":" + node.z()
                    + ",\"surface_y\":" + node.surfaceY()
                    + ",\"biome\":\"" + jsonEscape(node.biome()) + "\""
                    + ",\"macro\":\"" + node.macro() + "\""
                    + ",\"span_blocks\":" + node.spanBlocks()
                    + ",\"resolution\":\"" + node.resolution() + "\""
                    + "}\n");
        }
    }

    private static void writeStructures(
        BufferedWriter writer,
        Options options,
        List<ManifestNode> nodes,
        RegistryAccess.Frozen registryAccess,
        ChunkGenerator generator,
        RandomState randomState,
        ChunkGeneratorStructureState structureState,
        BlockPos portalCenter,
        net.minecraft.resources.ResourceKey<Structure> key,
        String type,
        int resources
    ) throws IOException {
        Registry<Structure> structureRegistry = registryAccess.lookupOrThrow(Registries.STRUCTURE);
        Holder.Reference<Structure> holder = structureRegistry.getOrThrow(key);
        List<StructurePlacement> placements = structureState.getPlacementsForStructure(holder);
        Set<Long> seen = new HashSet<>();
        int minChunkX = Math.floorDiv(portalCenter.getX() - options.radiusBlocks, 16);
        int maxChunkX = Math.floorDiv(portalCenter.getX() + options.radiusBlocks, 16);
        int minChunkZ = Math.floorDiv(portalCenter.getZ() - options.radiusBlocks, 16);
        int maxChunkZ = Math.floorDiv(portalCenter.getZ() + options.radiusBlocks, 16);

        for (StructurePlacement placement : placements) {
            if (!(placement instanceof RandomSpreadStructurePlacement randomSpread)) {
                continue;
            }
            int spacing = randomSpread.spacing();
            int minRegionX = Math.floorDiv(minChunkX, spacing) - 1;
            int maxRegionX = Math.floorDiv(maxChunkX, spacing) + 1;
            int minRegionZ = Math.floorDiv(minChunkZ, spacing) - 1;
            int maxRegionZ = Math.floorDiv(maxChunkZ, spacing) + 1;
            for (int regionZ = minRegionZ; regionZ <= maxRegionZ; ++regionZ) {
                for (int regionX = minRegionX; regionX <= maxRegionX; ++regionX) {
                    ChunkPos chunk = randomSpread.getPotentialStructureChunk(options.seed, regionX * spacing, regionZ * spacing);
                    if (chunk.x < minChunkX || chunk.x > maxChunkX || chunk.z < minChunkZ || chunk.z > maxChunkZ) {
                        continue;
                    }
                    if (!placement.isStructureChunk(structureState, chunk.x, chunk.z)) {
                        continue;
                    }
                    long packed = chunk.toLong();
                    if (!seen.add(packed)) {
                        continue;
                    }
                    BlockPos locate = placement.getLocatePos(chunk);
                    SurfaceBiome sample = sampleSurfaceBiome(generator, randomState, locate.getX(), locate.getZ());
                    if (!structureBiomeAllowed(type, sample.biome)) {
                        continue;
                    }
                    int node = nodeFor(nodes, locate.getX(), locate.getZ());
                    writer.write("{\"kind\":\"structure\""
                        + ",\"type\":\"" + type + "\""
                        + ",\"node\":" + node
                        + ",\"chunk_x\":" + chunk.x
                        + ",\"chunk_z\":" + chunk.z
                        + ",\"x\":" + locate.getX()
                        + ",\"z\":" + locate.getZ()
                        + ",\"surface_y\":" + sample.y
                        + ",\"biome\":\"" + jsonEscape(sample.biome) + "\""
                        + ",\"resource_count\":" + resources
                        + "}\n");
                }
            }
        }
    }

    private static int nodeFor(List<ManifestNode> nodes, int x, int z) {
        ManifestNode best = null;
        long bestContainArea = Long.MAX_VALUE;
        long bestDistSq = Long.MAX_VALUE;
        for (ManifestNode node : nodes) {
            long half = node.spanBlocks() / 2L;
            long dx = Math.abs((long)x - node.x());
            long dz = Math.abs((long)z - node.z());
            long distSq = dx * dx + dz * dz;
            if (dx <= half && dz <= half) {
                long area = (long)node.spanBlocks() * (long)node.spanBlocks();
                if (area < bestContainArea || (area == bestContainArea && distSq < bestDistSq)) {
                    best = node;
                    bestContainArea = area;
                    bestDistSq = distSq;
                }
            } else if (best == null && distSq < bestDistSq) {
                best = node;
                bestDistSq = distSq;
            }
        }
        return best != null ? best.id() : 0;
    }

    private static SurfaceBiome sampleSurfaceBiome(ChunkGenerator generator, RandomState randomState, int x, int z) {
        LevelHeightAccessor heightAccessor = LevelHeightAccessor.create(generator.getMinY(), generator.getGenDepth());
        int y = generator.getBaseHeight(x, z, Heightmap.Types.WORLD_SURFACE_WG, heightAccessor, randomState);
        Holder<Biome> biome = generator.getBiomeSource().getNoiseBiome(
            QuartPos.fromBlock(x),
            QuartPos.fromBlock(y),
            QuartPos.fromBlock(z),
            randomState.sampler()
        );
        return new SurfaceBiome(MCMacroStrongholdPortalDirectScanner.biomeName(biome), y);
    }

    private static boolean structureBiomeAllowed(String structureType, String biome) {
        String macro = macroBiome(biome);
        if (structureType.equals("woodland_mansion")) {
            return biome.endsWith(":dark_forest") || biome.endsWith(":pale_garden");
        }
        if (structureType.equals("pillager_outpost")) {
            return biome.endsWith(":plains")
                || biome.endsWith(":desert")
                || biome.endsWith(":savanna")
                || biome.endsWith(":snowy_plains")
                || biome.endsWith(":meadow")
                || biome.endsWith(":grove")
                || biome.endsWith(":snowy_slopes")
                || biome.endsWith(":frozen_peaks")
                || biome.endsWith(":jagged_peaks");
        }
        return true;
    }

    private static String macroBiome(String biome) {
        int colon = biome.indexOf(':');
        String path = colon >= 0 ? biome.substring(colon + 1) : biome;
        if (MCMacroStrongholdPortalDirectScanner.isSnowyBiomeName(biome)) {
            return "snowy";
        }
        if (path.contains("ocean") || path.contains("river")) {
            return "ocean";
        }
        if (path.contains("desert") || path.contains("badlands")) {
            return "desert";
        }
        if (path.contains("dark_forest") || path.contains("pale_garden")) {
            return "dark_forest";
        }
        if (path.contains("forest") || path.contains("taiga") || path.contains("jungle")) {
            return "forest";
        }
        if (path.contains("swamp")) {
            return "swamp";
        }
        if (path.contains("mountain") || path.contains("peaks") || path.contains("slope")) {
            return "mountain";
        }
        return "plains";
    }

    private static String jsonEscape(String text) {
        return text.replace("\\", "\\\\").replace("\"", "\\\"");
    }

    private record SurfaceBiome(String biome, int y) {
    }

    private record ManifestNode(int id, int gridX, int gridZ, int x, int z, int surfaceY,
                                String biome, String macro, int spanBlocks, String resolution) {
    }

    private static final class Options {
        long seed = 1L;
        int radiusBlocks = DEFAULT_RADIUS_BLOCKS;
        int nearRadiusBlocks = DEFAULT_NEAR_RADIUS_BLOCKS;
        int midRadiusBlocks = DEFAULT_MID_RADIUS_BLOCKS;
        int nearNodeSpanBlocks = DEFAULT_NEAR_NODE_SPAN_BLOCKS;
        int nodeSpanBlocks = DEFAULT_NODE_SPAN_BLOCKS;
        int outerNodeSpanBlocks = DEFAULT_OUTER_NODE_SPAN_BLOCKS;
        Path out = Paths.get("../MCMacro/seed_manifest.jsonl");
        Path runDir = Paths.get("run_mcmacro_seed_manifest");
        boolean help;

        static Options parse(String[] args) {
            Options options = new Options();
            for (int i = 0; i < args.length; ++i) {
                switch (args[i]) {
                    case "--help", "-h" -> options.help = true;
                    case "--seed" -> options.seed = Long.parseLong(require(args, ++i, "--seed"));
                    case "--radius" -> options.radiusBlocks = Integer.parseInt(require(args, ++i, "--radius"));
                    case "--near-radius" -> options.nearRadiusBlocks = Integer.parseInt(require(args, ++i, "--near-radius"));
                    case "--mid-radius" -> options.midRadiusBlocks = Integer.parseInt(require(args, ++i, "--mid-radius"));
                    case "--near-node-span" -> options.nearNodeSpanBlocks = Integer.parseInt(require(args, ++i, "--near-node-span"));
                    case "--node-span" -> options.nodeSpanBlocks = Integer.parseInt(require(args, ++i, "--node-span"));
                    case "--outer-node-span" -> options.outerNodeSpanBlocks = Integer.parseInt(require(args, ++i, "--outer-node-span"));
                    case "--out" -> options.out = Paths.get(require(args, ++i, "--out"));
                    case "--run-dir" -> options.runDir = Paths.get(require(args, ++i, "--run-dir"));
                    default -> throw new IllegalArgumentException("unknown option: " + args[i]);
                }
            }
            if (options.nearRadiusBlocks < options.nearNodeSpanBlocks) {
                throw new IllegalArgumentException("--near-radius must be at least --near-node-span");
            }
            if (options.midRadiusBlocks <= options.nearRadiusBlocks) {
                throw new IllegalArgumentException("--mid-radius must be greater than --near-radius");
            }
            if (options.radiusBlocks <= options.midRadiusBlocks) {
                throw new IllegalArgumentException("--radius must be greater than --mid-radius");
            }
            if (options.nearNodeSpanBlocks < 128) {
                throw new IllegalArgumentException("--near-node-span must be at least 128 blocks");
            }
            if (options.nodeSpanBlocks < 128) {
                throw new IllegalArgumentException("--node-span must be at least 128 blocks");
            }
            if (options.outerNodeSpanBlocks < options.nodeSpanBlocks) {
                throw new IllegalArgumentException("--outer-node-span must be at least --node-span");
            }
            return options;
        }

        static void printUsage() {
            System.out.println("Usage: gradlew exportMCMacroSeedManifest -PmcmacroSeed=<seed> [-PmcmacroManifestRadius=8192] [-PmcmacroManifestNodeSpan=1000]");
        }

        private static String require(String[] args, int index, String option) {
            if (index >= args.length) {
                throw new IllegalArgumentException(option + " requires a value");
            }
            return args[index];
        }
    }
}
