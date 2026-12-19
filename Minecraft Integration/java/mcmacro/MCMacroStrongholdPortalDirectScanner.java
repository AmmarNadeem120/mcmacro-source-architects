package mcmacro;

import com.mojang.authlib.yggdrasil.YggdrasilAuthenticationService;
import com.mojang.serialization.Lifecycle;
import java.io.BufferedWriter;
import java.io.File;
import java.io.IOException;
import java.net.Proxy;
import java.nio.file.Files;
import java.nio.file.StandardOpenOption;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.BitSet;
import java.util.concurrent.CompletionService;
import java.util.concurrent.ExecutorCompletionService;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.function.Predicate;
import javax.annotation.Nullable;
import net.minecraft.SharedConstants;
import net.minecraft.Util;
import net.minecraft.commands.Commands;
import net.minecraft.core.BlockPos;
import net.minecraft.core.Direction;
import net.minecraft.core.Holder;
import net.minecraft.core.HolderGetter;
import net.minecraft.core.QuartPos;
import net.minecraft.core.Registry;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.SectionPos;
import net.minecraft.core.particles.ParticleOptions;
import net.minecraft.core.registries.Registries;
import net.minecraft.server.Bootstrap;
import net.minecraft.server.MinecraftServer;
import net.minecraft.server.Services;
import net.minecraft.server.WorldLoader;
import net.minecraft.server.WorldStem;
import net.minecraft.server.dedicated.DedicatedServerProperties;
import net.minecraft.server.dedicated.DedicatedServerSettings;
import net.minecraft.server.packs.repository.PackRepository;
import net.minecraft.server.packs.repository.ServerPacksSource;
import net.minecraft.sounds.SoundEvent;
import net.minecraft.sounds.SoundSource;
import net.minecraft.util.RandomSource;
import net.minecraft.world.Difficulty;
import net.minecraft.world.DifficultyInstance;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.flag.FeatureFlagSet;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.GameRules;
import net.minecraft.world.level.GameType;
import net.minecraft.world.level.LevelHeightAccessor;
import net.minecraft.world.level.WorldGenLevel;
import net.minecraft.world.level.WorldDataConfiguration;
import net.minecraft.world.level.biome.Biome;
import net.minecraft.world.level.biome.BiomeManager;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.Blocks;
import net.minecraft.world.level.block.EndPortalFrameBlock;
import net.minecraft.world.level.block.entity.BlockEntity;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.level.border.WorldBorder;
import net.minecraft.world.level.chunk.ChunkAccess;
import net.minecraft.world.level.chunk.ChunkGenerator;
import net.minecraft.world.level.chunk.ChunkGeneratorStructureState;
import net.minecraft.world.level.chunk.ChunkSource;
import net.minecraft.world.level.chunk.ProtoChunk;
import net.minecraft.world.level.chunk.status.ChunkStatus;
import net.minecraft.world.level.chunk.UpgradeData;
import net.minecraft.world.level.dimension.DimensionType;
import net.minecraft.world.level.dimension.LevelStem;
import net.minecraft.world.level.entity.EntityTypeTest;
import net.minecraft.world.level.gameevent.GameEvent;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.levelgen.LegacyRandomSource;
import net.minecraft.world.level.levelgen.NoiseBasedChunkGenerator;
import net.minecraft.world.level.levelgen.NoiseGeneratorSettings;
import net.minecraft.world.level.levelgen.RandomState;
import net.minecraft.world.level.levelgen.RandomSupport;
import net.minecraft.world.level.levelgen.WorldDimensions;
import net.minecraft.world.level.levelgen.WorldOptions;
import net.minecraft.world.level.levelgen.WorldgenRandom;
import net.minecraft.world.level.levelgen.XoroshiroRandomSource;
import net.minecraft.world.level.levelgen.structure.BoundingBox;
import net.minecraft.world.level.levelgen.structure.BuiltinStructures;
import net.minecraft.world.level.levelgen.structure.Structure;
import net.minecraft.world.level.levelgen.structure.StructurePiece;
import net.minecraft.world.level.levelgen.structure.StructureStart;
import net.minecraft.world.level.levelgen.structure.pieces.StructurePiecesBuilder;
import net.minecraft.world.level.levelgen.structure.placement.ConcentricRingsStructurePlacement;
import net.minecraft.world.level.levelgen.structure.placement.StructurePlacement;
import net.minecraft.world.level.levelgen.structure.structures.StrongholdPieces;
import net.minecraft.world.level.lighting.LevelLightEngine;
import net.minecraft.world.level.material.Fluid;
import net.minecraft.world.level.material.FluidState;
import net.minecraft.world.level.material.Fluids;
import net.minecraft.world.level.storage.LevelData;
import net.minecraft.world.level.storage.LevelStorageSource;
import net.minecraft.world.level.storage.PrimaryLevelData;
import net.minecraft.world.level.storage.WorldData;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.Vec3;
import net.minecraft.world.ticks.BlackholeTickAccess;
import net.minecraft.world.ticks.LevelTickAccess;

public final class MCMacroStrongholdPortalDirectScanner {
    private static final int EXPECTED_STRONGHOLDS = 128;

    private MCMacroStrongholdPortalDirectScanner() {
    }

    public static void main(String[] args) throws Exception {
        Options options = Options.parse(args);
        if (options.help) {
            Options.printUsage();
            return;
        }
        Files.createDirectories(parentOrCurrent(options.out));
        Files.createDirectories(options.runDir);
        options.resolveStatePath();
        if (options.resetState) {
            Files.deleteIfExists(options.state);
        }

        SharedConstants.tryDetectVersion();
        Bootstrap.bootStrap();
        Bootstrap.validate();

        long scanStartSeed = options.startSeedSet || options.seedList != null ? options.startSeed : readCheckpoint(options.state, options.startSeed);
        if (options.seedList != null) {
            options.count = readSeedList(options.seedList).size();
        }
        long started = System.nanoTime();
        ScanTotals totals = new ScanTotals();
        try (BufferedWriter writer = Files.newBufferedWriter(
            options.out,
            StandardOpenOption.CREATE,
            options.resetState ? StandardOpenOption.TRUNCATE_EXISTING : StandardOpenOption.APPEND
        )) {
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_header\""
                + ",\"mode\":\"direct_vanilla_structure_replay\""
                + ",\"minecraft\":\"1.21.4\""
                + ",\"start_seed\":" + scanStartSeed
                + ",\"count\":" + options.count
                + ",\"stride\":" + options.stride
                + (options.seedList == null ? "" : ",\"seed_list\":\"" + jsonEscape(options.seedList.toString()) + "\"")
                + ",\"state\":\"" + jsonEscape(options.state.toString()) + "\""
                + ",\"strongholds_per_seed\":" + EXPECTED_STRONGHOLDS
                + ",\"require_snowy_portal_biome\":" + options.requireSnowyPortalBiome
                + ",\"snowy_radius_blocks\":" + options.snowyRadius
                + ",\"snowy_step_blocks\":" + options.snowyStep
                + (options.snowyY == null ? ",\"snowy_sample_mode\":\"surface_height\"" : ",\"snowy_sample_mode\":\"fixed_y\",\"snowy_sample_y\":" + options.snowyY)
                + ",\"verification\":\"vanilla_ring_positions_stronghold_pieces_and_structure_rng_replay\""
                + "}\n");

            Path bootstrapRunDir = options.runDir.resolve("bootstrap");
            Files.createDirectories(bootstrapRunDir);
            writeServerFiles(0L, bootstrapRunDir, "direct_scan_bootstrap");
            DedicatedServerSettings settings = new DedicatedServerSettings(bootstrapRunDir.resolve("server.properties"));
            settings.forceSave();
            LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(bootstrapRunDir);
            try (LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess("direct_scan_bootstrap")) {
                PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
                try (WorldStem worldStem = loadWorldStem(settings.getProperties(), packRepository)) {
                    RegistryAccess.Frozen registryAccess = worldStem.registries().compositeAccess();
                    totals = options.seedList == null
                        ? scanSeedRange(options, registryAccess, writer, scanStartSeed, started)
                        : scanSeedList(options, registryAccess, writer, started);
                }
            }

            double elapsed = (System.nanoTime() - started) / 1.0e9;
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_summary\""
                + ",\"mode\":\"direct_vanilla_structure_replay\""
                + ",\"seeds_scanned\":" + options.count
                + ",\"next_seed\":" + (options.seedList == null ? (scanStartSeed + options.count * options.stride) : scanStartSeed)
                + ",\"candidate_count\":" + totals.candidates
                + ",\"exact_12_eye_portals_found\":" + totals.exact12EyePortals
                + ",\"snowy_biome_rejections\":" + totals.snowyRejectedPortals
                + ",\"elapsed_seconds\":" + String.format(java.util.Locale.ROOT, "%.6f", elapsed)
                + "}\n");
            long nextSeed = options.seedList == null ? scanStartSeed + options.count * options.stride : scanStartSeed;
            System.out.printf("direct exact scan complete: %,d seeds, next seed %,d, %,d candidates, %.3fs%n",
                options.count, nextSeed, totals.candidates, elapsed);
        }
    }

    private static long readCheckpoint(Path state, long fallback) throws IOException {
        if (!Files.exists(state)) {
            return fallback;
        }
        for (String raw : Files.readAllLines(state)) {
            String line = raw.trim();
            if (line.isEmpty() || line.startsWith("#")) {
                continue;
            }
            int equals = line.indexOf('=');
            String value = equals >= 0 ? line.substring(equals + 1).trim() : line;
            if (!value.isEmpty()) {
                return Long.parseLong(value);
            }
        }
        return fallback;
    }

    private static void writeCheckpoint(Path state, long nextSeed, Path out) throws IOException {
        Files.createDirectories(parentOrCurrent(state));
        String text = "# MCMacro exact 12-eye stronghold scanner checkpoint\n"
            + "next_seed=" + nextSeed + "\n"
            + "out=" + out + "\n";
        Files.writeString(state, text, StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING);
    }

    private static ScanTotals scanSeedRange(
        Options options,
        RegistryAccess.Frozen registryAccess,
        BufferedWriter writer,
        long startSeed,
        long started
    ) throws Exception {
        if (options.threads <= 1 || options.count <= 1) {
            return scanSeedRangeSequential(options, registryAccess, writer, startSeed, started);
        }
        return scanSeedRangeParallel(options, registryAccess, writer, startSeed, started);
    }

    private static ScanTotals scanSeedList(
        Options options,
        RegistryAccess.Frozen registryAccess,
        BufferedWriter writer,
        long started
    ) throws IOException {
        List<Long> seeds = readSeedList(options.seedList);
        options.count = seeds.size();
        ScanTotals totals = new ScanTotals();
        long completed = 0L;
        for (long seed : seeds) {
            ScanResult result = scanWorldStem(seed, registryAccess, options);
            totals.add(result);
            if (writeCandidateIfPresent(writer, seed, result)) {
                totals.candidates++;
            }
            completed++;
            printProgressIfNeeded(options, started, completed, seed, totals.candidates);
        }
        return totals;
    }

    private static List<Long> readSeedList(Path path) throws IOException {
        List<Long> seeds = new ArrayList<>();
        for (String raw : Files.readAllLines(path)) {
            Long seed = extractSeed(raw);
            if (seed != null) {
                seeds.add(seed);
            }
        }
        return seeds;
    }

    @Nullable
    private static Long extractSeed(String line) {
        String trimmed = line.trim();
        if (trimmed.isEmpty() || trimmed.startsWith("#")) {
            return null;
        }
        int key = trimmed.indexOf("\"seed\"");
        if (key < 0) {
            return null;
        }
        int colon = trimmed.indexOf(':', key);
        if (colon < 0) {
            return null;
        }
        int start = colon + 1;
        while (start < trimmed.length() && Character.isWhitespace(trimmed.charAt(start))) {
            start++;
        }
        int end = start;
        if (end < trimmed.length() && trimmed.charAt(end) == '-') {
            end++;
        }
        while (end < trimmed.length() && Character.isDigit(trimmed.charAt(end))) {
            end++;
        }
        if (end == start) {
            return null;
        }
        return Long.parseLong(trimmed.substring(start, end));
    }

    private static ScanTotals scanSeedRangeSequential(
        Options options,
        RegistryAccess.Frozen registryAccess,
        BufferedWriter writer,
        long startSeed,
        long started
    ) throws IOException {
        ScanTotals totals = new ScanTotals();
        for (long offset = 0; offset < options.count; ++offset) {
            long seed = startSeed + offset * options.stride;
            ScanResult result = scanWorldStem(seed, registryAccess, options);
            totals.add(result);
            if (writeCandidateIfPresent(writer, seed, result)) {
                totals.candidates++;
            }
            writeCheckpoint(options.state, seed + options.stride, options.out);
            printProgressIfNeeded(options, started, offset + 1, seed + options.stride, totals.candidates);
        }
        return totals;
    }

    private static ScanTotals scanSeedRangeParallel(
        Options options,
        RegistryAccess.Frozen registryAccess,
        BufferedWriter writer,
        long startSeed,
        long started
    ) throws Exception {
        if (options.count > Integer.MAX_VALUE) {
            throw new IllegalArgumentException("Parallel exact scan currently supports count <= " + Integer.MAX_VALUE);
        }
        int total = (int)options.count;
        int threads = Math.max(1, Math.min(options.threads, total));
        BitSet completed = new BitSet(total);
        ScanTotals totals = new ScanTotals();
        int submitted = 0;
        int finished = 0;
        int checkpointIndex = 0;
        int maxInFlight = Math.max(threads * 2, threads);
        ExecutorService executor = Executors.newFixedThreadPool(threads);
        CompletionService<SeedScanOutput> completion = new ExecutorCompletionService<>(executor);
        try {
            while (submitted < total && submitted < maxInFlight) {
                submitScan(completion, registryAccess, options, startSeed, options.stride, submitted++);
            }
            while (finished < total) {
                Future<SeedScanOutput> future = completion.take();
                SeedScanOutput output = future.get();
                finished++;
                int index = (int)((output.seed - startSeed) / options.stride);
                completed.set(index);
                totals.add(output.result);
                if (writeCandidateIfPresent(writer, output.seed, output.result)) {
                    totals.candidates++;
                }
                while (checkpointIndex < total && completed.get(checkpointIndex)) {
                    checkpointIndex++;
                }
                writeCheckpoint(options.state, startSeed + checkpointIndex * options.stride, options.out);
                printProgressIfNeeded(options, started, finished, startSeed + checkpointIndex * options.stride, totals.candidates);
                while (submitted < total && submitted - finished < maxInFlight) {
                    submitScan(completion, registryAccess, options, startSeed, options.stride, submitted++);
                }
            }
        } finally {
            executor.shutdownNow();
        }
        return totals;
    }

    private static void submitScan(
        CompletionService<SeedScanOutput> completion,
        RegistryAccess.Frozen registryAccess,
        Options options,
        long startSeed,
        long stride,
        int index
    ) {
        long seed = startSeed + (long)index * stride;
        completion.submit(() -> new SeedScanOutput(seed, scanWorldStem(seed, registryAccess, options)));
    }

    private static boolean writeCandidateIfPresent(BufferedWriter writer, long seed, ScanResult result) throws IOException {
        if (result.candidate == null) {
            return false;
        }
        PortalCandidate c = result.candidate;
        writer.write("{\"kind\":\"mcmacro_12_eye_seed\""
            + ",\"seed\":" + seed
            + ",\"stronghold_index\":" + c.strongholdIndex
            + ",\"start_chunk\":[" + c.startChunk.x + "," + c.startChunk.z + "]"
            + ",\"portal_center\":[" + c.center.getX() + "," + c.center.getY() + "," + c.center.getZ() + "]"
            + ",\"portal_room_box\":[" + c.box.minX() + "," + c.box.minY() + "," + c.box.minZ()
            + "," + c.box.maxX() + "," + c.box.maxY() + "," + c.box.maxZ() + "]"
            + ",\"frame_count\":" + c.frameCount
            + ",\"eye_count\":" + c.eyeCount
            + ",\"end_portal_blocks\":" + c.endPortalBlocks
            + ",\"snowy_biome_nearby\":" + (c.snowyBiome != null)
            + (c.snowyBiome == null ? "" : ",\"snowy_biome\":\"" + jsonEscape(c.snowyBiome.biome) + "\""
                + ",\"snowy_distance_blocks\":" + String.format(java.util.Locale.ROOT, "%.3f", c.snowyBiome.distanceBlocks)
                + ",\"snowy_sample_pos\":[" + c.snowyBiome.pos.getX() + "," + c.snowyBiome.pos.getY() + "," + c.snowyBiome.pos.getZ() + "]"
                + ",\"snowy_filter_radius\":" + c.snowyBiome.radius)
            + ",\"verification\":\"direct_vanilla_structure_replay\""
            + "}\n");
        writer.flush();
        return true;
    }

    private static void printProgressIfNeeded(Options options, long started, long completed, long nextSeed, long candidates) {
        if (options.progress <= 0 || completed % options.progress != 0) {
            return;
        }
        double elapsed = (System.nanoTime() - started) / 1.0e9;
        System.out.printf(
            "direct exact scan: %,d / %,d seeds, next seed %,d, candidates %,d, %.2f seeds/sec, threads %d, stride %,d%n",
            completed,
            options.count,
            nextSeed,
            candidates,
            elapsed > 0.0 ? completed / elapsed : 0.0,
            options.threads,
            options.stride
        );
    }

    private static String jsonEscape(String value) {
        return value.replace("\\", "\\\\").replace("\"", "\\\"");
    }

    private static ScanResult scanSeed(long seed, Options options) throws Exception {
        Path seedRunDir = options.runDir.resolve("direct_" + Long.toUnsignedString(seed));
        Files.createDirectories(seedRunDir);
        writeServerFiles(seed, seedRunDir, "direct_scan");
        DedicatedServerSettings settings = new DedicatedServerSettings(seedRunDir.resolve("server.properties"));
        settings.forceSave();
        Services services = Services.create(new YggdrasilAuthenticationService(Proxy.NO_PROXY), new File("."));
        LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(seedRunDir);
        try (LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess("direct_scan")) {
            PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
            WorldStem worldStem = loadWorldStem(settings.getProperties(), packRepository);
            RegistryAccess.Frozen registryAccess = worldStem.registries().compositeAccess();
            return scanWorldStem(seed, registryAccess, options);
        }
    }

    static PortalCandidate findFirstTwelveEyePortal(long seed, RegistryAccess.Frozen registryAccess) {
        Registry<LevelStem> stems = registryAccess.lookupOrThrow(Registries.LEVEL_STEM);
        LevelStem overworld = stems.getOrThrow(LevelStem.OVERWORLD).value();
        ChunkGenerator generator = overworld.generator();
        RandomState randomState = randomStateFor(seed, registryAccess, generator);
        ChunkGeneratorStructureState structureState = generator.createState(registryAccess.lookupOrThrow(Registries.STRUCTURE_SET), randomState, seed);
        Registry<Structure> structureRegistry = registryAccess.lookupOrThrow(Registries.STRUCTURE);
        Holder.Reference<Structure> strongholdHolder = structureRegistry.getOrThrow(BuiltinStructures.STRONGHOLD);
        Structure stronghold = strongholdHolder.value();
        ConcentricRingsStructurePlacement rings = null;
        for (StructurePlacement placement : structureState.getPlacementsForStructure(strongholdHolder)) {
            if (placement instanceof ConcentricRingsStructurePlacement concentric) {
                rings = concentric;
                break;
            }
        }
        if (rings == null) {
            throw new IllegalStateException("No stronghold concentric-rings placement found");
        }
        List<ChunkPos> positions = structureState.getRingPositionsFor(rings);
        if (positions == null || positions.isEmpty()) {
            return null;
        }
        ChunkPos chunk = positions.get(0);
        GeneratedStronghold generated = generateStronghold(seed, stronghold, generator, chunk);
        if (generated.portalRoom == null) {
            return null;
        }
        BoundingBox box = generated.portalRoom.getBoundingBox();
        PortalCheck check = replayPortalPlacement(seed, registryAccess, overworld.type().value(), generator, structureRegistry, stronghold, generated.start, generated.portalRoom, box);
        if (check.frameCount == 12 && check.eyeCount == 12) {
            return new PortalCandidate(0, chunk, box, box.getCenter(), check.frameCount, check.eyeCount, check.endPortalBlocks, null);
        }
        return null;
    }

    static ScanResult scanWorldStem(long seed, RegistryAccess.Frozen registryAccess, Options options) {
        Registry<LevelStem> stems = registryAccess.lookupOrThrow(Registries.LEVEL_STEM);
        LevelStem overworld = stems.getOrThrow(LevelStem.OVERWORLD).value();
        ChunkGenerator generator = overworld.generator();
        RandomState randomState = randomStateFor(seed, registryAccess, generator);
        ChunkGeneratorStructureState structureState = generator.createState(registryAccess.lookupOrThrow(Registries.STRUCTURE_SET), randomState, seed);
        Registry<Structure> structureRegistry = registryAccess.lookupOrThrow(Registries.STRUCTURE);
        Holder.Reference<Structure> strongholdHolder = structureRegistry.getOrThrow(BuiltinStructures.STRONGHOLD);
        Structure stronghold = strongholdHolder.value();
        ConcentricRingsStructurePlacement rings = null;
        for (StructurePlacement placement : structureState.getPlacementsForStructure(strongholdHolder)) {
            if (placement instanceof ConcentricRingsStructurePlacement concentric) {
                rings = concentric;
                break;
            }
        }
        if (rings == null) {
            throw new IllegalStateException("No stronghold concentric-rings placement found");
        }
        List<ChunkPos> positions = structureState.getRingPositionsFor(rings);
        int checked = 0;
        int portalRooms = 0;
        int exact12EyePortals = 0;
        int snowyRejectedPortals = 0;
        for (int i = 0; i < positions.size(); ++i) {
            ChunkPos chunk = positions.get(i);
            GeneratedStronghold generated = generateStronghold(seed, stronghold, generator, chunk);
            checked++;
            if (generated.portalRoom == null) {
                continue;
            }
            portalRooms++;
            BoundingBox box = generated.portalRoom.getBoundingBox();
            PortalCheck check = replayPortalPlacement(seed, registryAccess, overworld.type().value(), generator, structureRegistry, stronghold, generated.start, generated.portalRoom, box);
            if (check.frameCount == 12 && check.eyeCount == 12) {
                exact12EyePortals++;
                SnowyBiomeMatch snowyBiome = findSnowyBiomeNearPortal(generator, randomState, box.getCenter(), options);
                if (options.requireSnowyPortalBiome && snowyBiome == null) {
                    snowyRejectedPortals++;
                    continue;
                }
                return new ScanResult(checked, portalRooms, exact12EyePortals, snowyRejectedPortals, new PortalCandidate(i, chunk, box, box.getCenter(), check.frameCount, check.eyeCount, check.endPortalBlocks, snowyBiome));
            }
        }
        return new ScanResult(checked, portalRooms, exact12EyePortals, snowyRejectedPortals, null);
    }

    @Nullable
    private static SnowyBiomeMatch findSnowyBiomeNearPortal(ChunkGenerator generator, RandomState randomState, BlockPos portalCenter, Options options) {
        int radius = Math.max(0, options.snowyRadius);
        int step = Math.max(1, options.snowyStep);
        LevelHeightAccessor heightAccessor = LevelHeightAccessor.create(generator.getMinY(), generator.getGenDepth());
        SnowyBiomeMatch best = null;
        for (int dz = -radius; dz <= radius; dz += step) {
            for (int dx = -radius; dx <= radius; dx += step) {
                double distSq = (double)dx * dx + (double)dz * dz;
                if (distSq > (double)radius * radius) {
                    continue;
                }
                int x = portalCenter.getX() + dx;
                int z = portalCenter.getZ() + dz;
                int y = options.snowyY == null
                    ? generator.getBaseHeight(x, z, Heightmap.Types.WORLD_SURFACE_WG, heightAccessor, randomState)
                    : options.snowyY;
                Holder<Biome> biome = generator.getBiomeSource().getNoiseBiome(
                    QuartPos.fromBlock(x),
                    QuartPos.fromBlock(y),
                    QuartPos.fromBlock(z),
                    randomState.sampler()
                );
                String name = biomeName(biome);
                if (!isSnowyBiomeName(name)) {
                    continue;
                }
                double distance = Math.sqrt(distSq);
                if (best == null || distance < best.distanceBlocks) {
                    best = new SnowyBiomeMatch(name, new BlockPos(x, y, z), distance, radius);
                }
            }
        }
        return best;
    }

    static String biomeName(Holder<Biome> biome) {
        return biome.unwrapKey()
            .map(key -> key.location().toString())
            .orElse("unknown");
    }

    static boolean isSnowyBiomeName(String biomeName) {
        int colon = biomeName.indexOf(':');
        String path = colon >= 0 ? biomeName.substring(colon + 1) : biomeName;
        return path.equals("snowy_plains")
            || path.equals("ice_spikes")
            || path.equals("snowy_taiga")
            || path.equals("grove")
            || path.equals("snowy_slopes")
            || path.equals("frozen_peaks")
            || path.equals("jagged_peaks")
            || path.equals("frozen_river")
            || path.equals("snowy_beach")
            || path.equals("frozen_ocean")
            || path.equals("deep_frozen_ocean");
    }

    static RandomState randomStateFor(long seed, RegistryAccess.Frozen registryAccess, ChunkGenerator generator) {
        if (generator instanceof NoiseBasedChunkGenerator noise) {
            return RandomState.create(noise.generatorSettings().value(), registryAccess.lookupOrThrow(Registries.NOISE), seed);
        }
        return RandomState.create(registryAccess, NoiseGeneratorSettings.OVERWORLD, seed);
    }

    private static synchronized GeneratedStronghold generateStronghold(long seed, Structure stronghold, ChunkGenerator generator, ChunkPos chunk) {
        WorldgenRandom random = new WorldgenRandom(new LegacyRandomSource(0L));
        StructurePiecesBuilder builder = new StructurePiecesBuilder();
        StrongholdPieces.StartPiece startPiece;
        int attempt = 0;
        do {
            builder.clear();
            random.setLargeFeatureSeed(seed + (long)(attempt++), chunk.x, chunk.z);
            StrongholdPieces.resetPieces();
            startPiece = new StrongholdPieces.StartPiece(random, chunk.getBlockX(2), chunk.getBlockZ(2));
            builder.addPiece(startPiece);
            startPiece.addChildren(startPiece, builder, random);
            List<StructurePiece> pending = startPiece.pendingChildren;
            while (!pending.isEmpty()) {
                int j = random.nextInt(pending.size());
                StructurePiece piece = pending.remove(j);
                piece.addChildren(startPiece, builder, random);
            }
            builder.moveBelowSeaLevel(generator.getSeaLevel(), generator.getMinY(), random, 10);
        } while (builder.isEmpty() || startPiece.portalRoomPiece == null);
        return new GeneratedStronghold(new StructureStart(stronghold, chunk, 0, builder.build()), startPiece.portalRoomPiece);
    }

    private static PortalCheck replayPortalPlacement(
        long seed,
        RegistryAccess.Frozen registryAccess,
        DimensionType dimensionType,
        ChunkGenerator generator,
        Registry<Structure> structures,
        Structure stronghold,
        StructureStart start,
        StructurePiece portalRoom,
        BoundingBox portalBox
    ) {
        PortalProbeWorld world = new PortalProbeWorld(seed, registryAccess, dimensionType, portalBox);
        int step = stronghold.step().ordinal();
        int featureIndex = 0;
        for (Structure structure : structures) {
            if (structure.step().ordinal() == step) {
                if (structure == stronghold) {
                    break;
                }
                featureIndex++;
            }
        }

        int minChunkX = SectionPos.blockToSectionCoord(portalBox.minX());
        int minChunkZ = SectionPos.blockToSectionCoord(portalBox.minZ());
        int maxChunkX = SectionPos.blockToSectionCoord(portalBox.maxX());
        int maxChunkZ = SectionPos.blockToSectionCoord(portalBox.maxZ());
        List<StructurePiece> pieces = start.getPieces();
        BlockPos anchor = pieces.isEmpty()
            ? BlockPos.ZERO
            : new BlockPos(pieces.get(0).getBoundingBox().getCenter().getX(), pieces.get(0).getBoundingBox().minY(), pieces.get(0).getBoundingBox().getCenter().getZ());
        for (int cz = minChunkZ; cz <= maxChunkZ; ++cz) {
            for (int cx = minChunkX; cx <= maxChunkX; ++cx) {
                ChunkPos chunk = new ChunkPos(cx, cz);
                BoundingBox area = writableArea(chunk, dimensionType);
                BlockPos origin = SectionPos.of(chunk, dimensionType.minY() >> 4).origin();
                WorldgenRandom random = new WorldgenRandom(new XoroshiroRandomSource(RandomSupport.generateUniqueSeed()));
                long decorationSeed = random.setDecorationSeed(seed, origin.getX(), origin.getZ());
                random.setFeatureSeed(decorationSeed, featureIndex, step);
                for (StructurePiece piece : pieces) {
                    if (!piece.getBoundingBox().intersects(area)) {
                        continue;
                    }
                    if (piece == portalRoom) {
                        world.addPortalCheck(probePortalRoom(piece, random, area));
                        break;
                    }
                    piece.postProcess(world, null, generator, random, area, chunk, anchor);
                }
            }
        }
        return world.portalCheck();
    }

    private static PortalCheck probePortalRoom(StructurePiece portalRoom, RandomSource random, BoundingBox area) {
        consumePortalRoomPreEyeRandom(random);
        boolean[] eyes = new boolean[12];
        boolean complete = true;
        for (int i = 0; i < eyes.length; ++i) {
            eyes[i] = random.nextFloat() > 0.9F;
            complete &= eyes[i];
        }

        int frames = 0;
        int eyeCount = 0;
        int[][] frameLocal = {
            {4, 3, 8}, {5, 3, 8}, {6, 3, 8},
            {4, 3, 12}, {5, 3, 12}, {6, 3, 12},
            {3, 3, 9}, {3, 3, 10}, {3, 3, 11},
            {7, 3, 9}, {7, 3, 10}, {7, 3, 11}
        };
        for (int i = 0; i < frameLocal.length; ++i) {
            BlockPos pos = worldPos(portalRoom, frameLocal[i][0], frameLocal[i][1], frameLocal[i][2]);
            if (area.isInside(pos)) {
                frames++;
                if (eyes[i]) {
                    eyeCount++;
                }
            }
        }

        int portals = 0;
        if (complete) {
            for (int x = 4; x <= 6; ++x) {
                for (int z = 9; z <= 11; ++z) {
                    if (area.isInside(worldPos(portalRoom, x, 3, z))) {
                        portals++;
                    }
                }
            }
        }
        return new PortalCheck(frames, eyeCount, portals);
    }

    private static void consumePortalRoomPreEyeRandom(RandomSource random) {
        consumeSelectorBox(random, 0, 0, 0, 10, 7, 15);
        consumeSelectorBox(random, 1, 6, 1, 1, 6, 14);
        consumeSelectorBox(random, 9, 6, 1, 9, 6, 14);
        consumeSelectorBox(random, 2, 6, 1, 8, 6, 2);
        consumeSelectorBox(random, 2, 6, 14, 8, 6, 14);
        consumeSelectorBox(random, 1, 1, 1, 2, 1, 4);
        consumeSelectorBox(random, 8, 1, 1, 9, 1, 4);
        consumeSelectorBox(random, 3, 1, 8, 7, 1, 12);
        consumeSelectorBox(random, 4, 1, 5, 6, 1, 7);
        consumeSelectorBox(random, 4, 2, 6, 6, 2, 7);
        consumeSelectorBox(random, 4, 3, 7, 6, 3, 7);
    }

    private static void consumeSelectorBox(RandomSource random, int minX, int minY, int minZ, int maxX, int maxY, int maxZ) {
        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                for (int z = minZ; z <= maxZ; ++z) {
                    if (y == minY || y == maxY || x == minX || x == maxX || z == minZ || z == maxZ) {
                        random.nextFloat();
                    }
                }
            }
        }
    }

    private static BlockPos worldPos(StructurePiece piece, int x, int y, int z) {
        return new BlockPos(worldX(piece, x, z), worldY(piece, y), worldZ(piece, x, z));
    }

    private static int worldX(StructurePiece piece, int x, int z) {
        Direction direction = piece.getOrientation();
        BoundingBox box = piece.getBoundingBox();
        if (direction == null) {
            return x;
        }
        return switch (direction) {
            case NORTH, SOUTH -> box.minX() + x;
            case WEST -> box.maxX() - z;
            case EAST -> box.minX() + z;
            default -> x;
        };
    }

    private static int worldY(StructurePiece piece, int y) {
        return piece.getOrientation() == null ? y : y + piece.getBoundingBox().minY();
    }

    private static int worldZ(StructurePiece piece, int x, int z) {
        Direction direction = piece.getOrientation();
        BoundingBox box = piece.getBoundingBox();
        if (direction == null) {
            return z;
        }
        return switch (direction) {
            case NORTH -> box.maxZ() - z;
            case SOUTH -> box.minZ() + z;
            case WEST, EAST -> box.minZ() + x;
            default -> z;
        };
    }

    private static BoundingBox writableArea(ChunkPos chunk, DimensionType dimensionType) {
        int minX = chunk.getMinBlockX();
        int minZ = chunk.getMinBlockZ();
        return new BoundingBox(minX, dimensionType.minY() + 1, minZ, minX + 15, dimensionType.minY() + dimensionType.height() - 1, minZ + 15);
    }

    static WorldStem loadWorldStem(DedicatedServerProperties properties, PackRepository packRepository) throws Exception {
        WorldDataConfiguration dataConfig = new WorldDataConfiguration(properties.initialDataPackConfiguration, net.minecraft.world.flag.FeatureFlags.DEFAULT_FLAGS);
        WorldLoader.PackConfig packConfig = new WorldLoader.PackConfig(packRepository, dataConfig, false, true);
        WorldLoader.InitConfig initConfig = new WorldLoader.InitConfig(packConfig, Commands.CommandSelection.DEDICATED, properties.functionPermissionLevel);
        return Util.<WorldStem>blockUntilDone(background -> WorldLoader.load(
            initConfig,
            context -> {
                Registry<LevelStem> levelStemRegistry = context.datapackDimensions().lookupOrThrow(Registries.LEVEL_STEM);
                net.minecraft.world.level.LevelSettings levelSettings = new net.minecraft.world.level.LevelSettings(
                    properties.levelName,
                    properties.gamemode,
                    properties.hardcore,
                    properties.difficulty,
                    false,
                    new GameRules(context.dataConfiguration().enabledFeatures()),
                    context.dataConfiguration()
                );
                WorldOptions worldOptions = properties.worldOptions;
                WorldDimensions worldDimensions = properties.createDimensions(context.datapackWorldgen());
                WorldDimensions.Complete complete = worldDimensions.bake(levelStemRegistry);
                Lifecycle lifecycle = complete.lifecycle().add(context.datapackWorldgen().allRegistriesLifecycle());
                return new WorldLoader.DataLoadOutput<>(
                    new PrimaryLevelData(levelSettings, worldOptions, complete.specialWorldProperty(), lifecycle),
                    complete.dimensionsRegistryAccess()
                );
            },
            WorldStem::new,
            Util.backgroundExecutor(),
            background
        )).get();
    }

    static void writeServerFiles(long seed, Path runDir, String worldName) throws IOException {
        Files.writeString(runDir.resolve("eula.txt"), "eula=true\n");
        Files.writeString(runDir.resolve("server.properties"),
            "level-name=" + worldName + "\n"
                + "level-seed=" + seed + "\n"
                + "generate-structures=true\n"
                + "gamemode=creative\n"
                + "difficulty=normal\n"
                + "online-mode=false\n"
                + "server-port=0\n");
    }

    static Path parentOrCurrent(Path path) {
        Path parent = path.getParent();
        return parent == null ? Paths.get(".") : parent;
    }

    private record GeneratedStronghold(StructureStart start, @Nullable StructurePiece portalRoom) {
    }

    private static final class ScanTotals {
        long candidates;
        long exact12EyePortals;
        long snowyRejectedPortals;

        void add(ScanResult result) {
            this.exact12EyePortals += result.exact12EyePortals;
            this.snowyRejectedPortals += result.snowyRejectedPortals;
        }
    }

    record ScanResult(int strongholdsChecked, int portalRoomsChecked, int exact12EyePortals, int snowyRejectedPortals, @Nullable PortalCandidate candidate) {
    }

    private record SeedScanOutput(long seed, ScanResult result) {
    }

    record PortalCandidate(int strongholdIndex, ChunkPos startChunk, BoundingBox box, BlockPos center, int frameCount, int eyeCount, int endPortalBlocks, @Nullable SnowyBiomeMatch snowyBiome) {
    }

    record SnowyBiomeMatch(String biome, BlockPos pos, double distanceBlocks, int radius) {
    }

    private record PortalCheck(int frameCount, int eyeCount, int endPortalBlocks) {
    }

    private static final class PortalProbeWorld implements WorldGenLevel {
        private final long seed;
        private final RegistryAccess.Frozen registryAccess;
        private final DimensionType dimensionType;
        private final BoundingBox portalBox;
        private final LevelData levelData = new SimpleLevelData();
        private final RandomSource random = RandomSource.create(1L);
        private final WorldBorder border = new WorldBorder();
        private final Map<Long, ChunkAccess> chunks = new HashMap<>();
        private int frameCount;
        private int eyeCount;
        private int endPortalCount;

        PortalProbeWorld(long seed, RegistryAccess.Frozen registryAccess, DimensionType dimensionType, BoundingBox portalBox) {
            this.seed = seed;
            this.registryAccess = registryAccess;
            this.dimensionType = dimensionType;
            this.portalBox = portalBox;
        }

        PortalCheck portalCheck() {
            return new PortalCheck(this.frameCount, this.eyeCount, this.endPortalCount);
        }

        void addPortalCheck(PortalCheck check) {
            this.frameCount += check.frameCount;
            this.eyeCount += check.eyeCount;
            this.endPortalCount += check.endPortalBlocks;
        }

        private void observePortalBlock(BlockPos pos, BlockState state) {
            if (!this.portalBox.isInside(pos)) {
                return;
            }
            if (state.is(Blocks.END_PORTAL_FRAME)) {
                this.frameCount++;
                if (Boolean.TRUE.equals(state.getValue(EndPortalFrameBlock.HAS_EYE))) {
                    this.eyeCount++;
                }
            } else if (state.is(Blocks.END_PORTAL)) {
                this.endPortalCount++;
            }
        }

        @Override public long getSeed() { return this.seed; }
        @Override public boolean setBlock(BlockPos pos, BlockState state, int flags, int recursionLeft) { observePortalBlock(pos, state); return true; }
        @Override public boolean removeBlock(BlockPos pos, boolean moving) { return true; }
        @Override public boolean destroyBlock(BlockPos pos, boolean drop, @Nullable Entity entity, int recursionLeft) { return true; }
        @Override public BlockState getBlockState(BlockPos pos) { return Blocks.AIR.defaultBlockState(); }
        @Override public FluidState getFluidState(BlockPos pos) { return Fluids.EMPTY.defaultFluidState(); }
        @Override public @Nullable BlockEntity getBlockEntity(BlockPos pos) { return null; }
        @Override public @Nullable ChunkAccess getChunk(int x, int z, ChunkStatus status, boolean create) {
            long key = ChunkPos.asLong(x, z);
            ChunkAccess chunk = this.chunks.get(key);
            if (chunk == null && create) {
                Registry<Biome> biomes = this.registryAccess.lookupOrThrow(Registries.BIOME);
                chunk = new ProtoChunk(new ChunkPos(x, z), UpgradeData.EMPTY, this, biomes, null);
                this.chunks.put(key, chunk);
            }
            return chunk;
        }
        @Override public boolean hasChunk(int x, int z) { return true; }
        @Override public int getHeight(Heightmap.Types type, int x, int z) { return 64; }
        @Override public int getSkyDarken() { return 0; }
        @Override public BiomeManager getBiomeManager() { return new BiomeManager(this, 0L); }
        @Override public Holder<Biome> getUncachedNoiseBiome(int x, int y, int z) { return this.registryAccess.lookupOrThrow(Registries.BIOME).getOrThrow(net.minecraft.world.level.biome.Biomes.PLAINS); }
        @Override public boolean isClientSide() { return false; }
        @Override public int getSeaLevel() { return 63; }
        @Override public DimensionType dimensionType() { return this.dimensionType; }
        @Override public RegistryAccess registryAccess() { return this.registryAccess; }
        @Override public FeatureFlagSet enabledFeatures() { return net.minecraft.world.flag.FeatureFlags.DEFAULT_FLAGS; }
        @Override public float getShade(net.minecraft.core.Direction direction, boolean shade) { return 1.0F; }
        @Override public LevelLightEngine getLightEngine() { return null; }
        @Override public WorldBorder getWorldBorder() { return this.border; }
        @Override public LevelData getLevelData() { return this.levelData; }
        @Override public DifficultyInstance getCurrentDifficultyAt(BlockPos pos) { return new DifficultyInstance(Difficulty.NORMAL, 0L, 0L, 0.0F); }
        @Override public @Nullable MinecraftServer getServer() { return null; }
        @Override public ChunkSource getChunkSource() { return null; }
        @Override public RandomSource getRandom() { return this.random; }
        @Override public void playSound(@Nullable Player player, BlockPos pos, SoundEvent event, SoundSource source, float volume, float pitch) {}
        @Override public void addParticle(ParticleOptions particle, double x, double y, double z, double dx, double dy, double dz) {}
        @Override public void levelEvent(@Nullable Player player, int event, BlockPos pos, int data) {}
        @Override public void gameEvent(Holder<GameEvent> event, Vec3 pos, GameEvent.Context context) {}
        @Override public long nextSubTickCount() { return 0L; }
        @Override public LevelTickAccess<Block> getBlockTicks() { return BlackholeTickAccess.emptyLevelList(); }
        @Override public LevelTickAccess<Fluid> getFluidTicks() { return BlackholeTickAccess.emptyLevelList(); }
        @Override public List<Entity> getEntities(@Nullable Entity entity, AABB box, Predicate<? super Entity> predicate) { return List.of(); }
        @Override public <T extends Entity> List<T> getEntities(EntityTypeTest<Entity, T> test, AABB box, Predicate<? super T> predicate) { return List.of(); }
        @Override public List<? extends Player> players() { return List.of(); }
        @Override public boolean isStateAtPosition(BlockPos pos, Predicate<BlockState> predicate) { return predicate.test(this.getBlockState(pos)); }
        @Override public boolean isFluidAtPosition(BlockPos pos, Predicate<FluidState> predicate) { return predicate.test(this.getFluidState(pos)); }
        @Override public @Nullable net.minecraft.server.level.ServerLevel getLevel() { return null; }
    }

    private static final class SimpleLevelData implements LevelData {
        @Override public BlockPos getSpawnPos() { return BlockPos.ZERO; }
        @Override public float getSpawnAngle() { return 0.0F; }
        @Override public long getGameTime() { return 0L; }
        @Override public long getDayTime() { return 0L; }
        @Override public boolean isThundering() { return false; }
        @Override public boolean isRaining() { return false; }
        @Override public void setRaining(boolean raining) {}
        @Override public boolean isHardcore() { return false; }
        @Override public Difficulty getDifficulty() { return Difficulty.NORMAL; }
        @Override public boolean isDifficultyLocked() { return false; }
    }

    private static final class Options {
        long startSeed = 0L;
        boolean startSeedSet;
        long count = 1L;
        long progress = 1L;
        long stride = 1L;
        int threads = 1;
        Path seedList;
        Path out = Paths.get("../MCMacro/stronghold_12_eye_verified.jsonl");
        Path state;
        Path runDir = Paths.get("run_mcmacro_portal_direct_scan");
        boolean resetState;
        boolean requireSnowyPortalBiome;
        int snowyRadius = 64;
        int snowyStep = 16;
        @Nullable Integer snowyY;
        boolean help;

        static Options parse(String[] args) {
            Options options = new Options();
            for (int i = 0; i < args.length; ++i) {
                String arg = args[i];
                if ("--help".equals(arg) || "-h".equals(arg)) {
                    options.help = true;
                } else if ("--start-seed".equals(arg) && i + 1 < args.length) {
                    options.startSeed = Long.parseLong(args[++i]);
                    options.startSeedSet = true;
                } else if ("--count".equals(arg) && i + 1 < args.length) {
                    options.count = Long.parseLong(args[++i]);
                } else if ("--out".equals(arg) && i + 1 < args.length) {
                    options.out = Paths.get(args[++i]);
                } else if ("--seed-list".equals(arg) && i + 1 < args.length) {
                    options.seedList = Paths.get(args[++i]);
                } else if ("--state".equals(arg) && i + 1 < args.length) {
                    options.state = Paths.get(args[++i]);
                } else if ("--run-dir".equals(arg) && i + 1 < args.length) {
                    options.runDir = Paths.get(args[++i]);
                } else if ("--progress".equals(arg) && i + 1 < args.length) {
                    options.progress = Long.parseLong(args[++i]);
                } else if ("--stride".equals(arg) && i + 1 < args.length) {
                    options.stride = Long.parseLong(args[++i]);
                } else if ("--threads".equals(arg) && i + 1 < args.length) {
                    options.threads = Math.max(1, Integer.parseInt(args[++i]));
                } else if ("--require-snowy-portal-biome".equals(arg)) {
                    options.requireSnowyPortalBiome = true;
                } else if ("--snowy-radius".equals(arg) && i + 1 < args.length) {
                    options.snowyRadius = Math.max(0, Integer.parseInt(args[++i]));
                } else if ("--snowy-step".equals(arg) && i + 1 < args.length) {
                    options.snowyStep = Math.max(1, Integer.parseInt(args[++i]));
                } else if ("--snowy-y".equals(arg) && i + 1 < args.length) {
                    options.snowyY = Integer.valueOf(args[++i]);
                } else if ("--reset-state".equals(arg)) {
                    options.resetState = true;
                } else if ("--keep-worlds".equals(arg)) {
                    // Accepted for compatibility with the older scanner task. The direct scanner
                    // only creates one bootstrap world directory, so there is nothing per-seed to keep.
                } else {
                    throw new IllegalArgumentException("Unknown or incomplete argument: " + arg);
                }
            }
            if (options.count < 0) {
                throw new IllegalArgumentException("--count must be non-negative");
            }
            if (options.stride < 1) {
                throw new IllegalArgumentException("--stride must be at least 1");
            }
            return options;
        }

        void resolveStatePath() {
            if (this.state != null) {
                return;
            }
            Path fileName = this.out.getFileName();
            String name = fileName == null ? "stronghold_12_eye_verified.jsonl" : fileName.toString();
            Path parent = this.out.getParent();
            this.state = (parent == null ? Paths.get(name + ".state") : parent.resolve(name + ".state"));
        }

        static void printUsage() {
            System.out.println("Usage: gradlew scanMCMacroStrongholdPortalsExact -PmcmacroScanCount=1000");
            System.out.println("Resumes from the checkpoint file next to the output JSONL unless -PmcmacroScanStart is supplied.");
            System.out.println("Use -PmcmacroScanStride=N for process-level sharding; shard i starts at base+i and strides by N.");
            System.out.println("Use -PmcmacroScanSeedList=FILE to verify native prefilter JSONL rows instead of scanning a range.");
            System.out.println("Use -PmcmacroRequireSnowyPortalBiome=true to keep only verified 12-eye portals under/near snowy biomes.");
            System.out.println("The snowy filter samples vanilla surface height by default; pass -PmcmacroSnowyY=N only for a fixed-Y debug check.");
        }
    }
}
