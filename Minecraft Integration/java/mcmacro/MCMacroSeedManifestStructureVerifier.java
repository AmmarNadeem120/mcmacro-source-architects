package mcmacro;

import com.mojang.authlib.yggdrasil.YggdrasilAuthenticationService;
import com.mojang.authlib.GameProfile;
import com.mojang.datafixers.DataFixer;
import java.io.File;
import java.io.IOException;
import java.net.Proxy;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.HashSet;
import java.util.HashMap;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Set;
import net.minecraft.core.BlockPos;
import net.minecraft.SharedConstants;
import net.minecraft.Util;
import net.minecraft.core.Holder;
import net.minecraft.core.HolderGetter;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.SectionPos;
import net.minecraft.core.registries.Registries;
import net.minecraft.server.Bootstrap;
import net.minecraft.server.MinecraftServer;
import net.minecraft.server.Services;
import net.minecraft.server.WorldStem;
import net.minecraft.server.dedicated.DedicatedServerSettings;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.server.level.progress.ChunkProgressListenerFactory;
import net.minecraft.server.level.progress.LoggerChunkProgressListener;
import net.minecraft.server.packs.repository.PackRepository;
import net.minecraft.server.packs.repository.ServerPacksSource;
import net.minecraft.server.players.PlayerList;
import net.minecraft.util.datafix.DataFixers;
import net.minecraft.util.debugchart.LocalSampleLogger;
import net.minecraft.util.debugchart.SampleLogger;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.block.Blocks;
import net.minecraft.world.level.chunk.ChunkAccess;
import net.minecraft.world.level.chunk.status.ChunkStatus;
import net.minecraft.world.level.chunk.ChunkGeneratorStructureState;
import net.minecraft.world.level.levelgen.structure.BoundingBox;
import net.minecraft.world.level.levelgen.structure.BuiltinStructures;
import net.minecraft.world.level.levelgen.structure.Structure;
import net.minecraft.world.level.levelgen.structure.StructureCheckResult;
import net.minecraft.world.level.levelgen.structure.StructureStart;
import net.minecraft.world.level.levelgen.structure.placement.StructurePlacement;
import net.minecraft.world.level.storage.LevelStorageSource;

public final class MCMacroSeedManifestStructureVerifier {
    private MCMacroSeedManifestStructureVerifier() {
    }

    public static void main(String[] args) throws Exception {
        Options options = Options.parse(args);
        if (options.help) {
            Options.printUsage();
            return;
        }
        ManifestData manifest = readManifest(options.manifest);
        if (options.seedSet && options.seed != manifest.seed) {
            throw new IOException("--seed does not match manifest seed");
        }
        options.seed = manifest.seed;

        Files.createDirectories(options.runDir);
        SharedConstants.tryDetectVersion();
        Bootstrap.bootStrap();
        Bootstrap.validate();
        Util.startTimerHackThread();

        String worldName = "mcmacro_manifest_verify_" + Long.toUnsignedString(options.seed);
        MCMacroStrongholdPortalDirectScanner.writeServerFiles(options.seed, options.runDir, worldName);
        DedicatedServerSettings settings = new DedicatedServerSettings(options.runDir.resolve("server.properties"));
        settings.forceSave();
        Services services = Services.create(new YggdrasilAuthenticationService(Proxy.NO_PROXY), new File("."));
        LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(options.runDir);
        try (LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess(worldName)) {
            PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
            try (WorldStem worldStem = MCMacroStrongholdPortalDirectScanner.loadWorldStem(settings.getProperties(), packRepository)) {
                RegistryAccess.Frozen registryAccess = worldStem.registries().compositeAccess();
                storageAccess.saveDataTag(registryAccess, worldStem.worldData());
                VerifyServer server = MinecraftServer.spin(thread -> new VerifyServer(
                    thread,
                    storageAccess,
                    packRepository,
                    worldStem,
                    DataFixers.getDataFixer(),
                    services,
                    LoggerChunkProgressListener::createFromGameruleRadius,
                    manifest,
                    options.limit
                ));
                server.waitUntilDone();
                if (server.failure != null) {
                    throw server.failure;
                }
                if (options.filteredOut != null) {
                    manifest.writeFiltered(options.filteredOut);
                }
            }
        }
    }

    private static ManifestData readManifest(Path path) throws IOException {
        ManifestData data = new ManifestData();
        for (String line : Files.readAllLines(path)) {
            int lineIndex = data.lines.size();
            data.lines.add(line);
            if (line.contains("\"kind\":\"mcmacro_seed_manifest_header\"")) {
                data.seed = getLong(line, "seed", 0L);
            } else if (line.contains("\"kind\":\"structure\"")) {
                String type = getString(line, "type");
                int chunkX = (int)getLong(line, "chunk_x", 0L);
                int chunkZ = (int)getLong(line, "chunk_z", 0L);
                int x = (int)getLong(line, "x", 0L);
                int z = (int)getLong(line, "z", 0L);
                data.structureLineIndexes.add(lineIndex);
                data.structures.add(new ManifestStructure(type, chunkX, chunkZ, x, z, lineIndex));
            }
        }
        if (data.structures.isEmpty()) {
            throw new IOException("manifest contains no structure rows: " + path);
        }
        return data;
    }

    private static long getLong(String line, String key, long fallback) {
        String pattern = "\"" + key + "\":";
        int p = line.indexOf(pattern);
        if (p < 0) {
            return fallback;
        }
        p += pattern.length();
        int end = p;
        while (end < line.length() && "-0123456789".indexOf(line.charAt(end)) >= 0) {
            end++;
        }
        return Long.parseLong(line.substring(p, end));
    }

    private static String getString(String line, String key) {
        String pattern = "\"" + key + "\":\"";
        int p = line.indexOf(pattern);
        if (p < 0) {
            return "";
        }
        p += pattern.length();
        int end = line.indexOf('"', p);
        return end < 0 ? "" : line.substring(p, end);
    }

    private static final class VerifyServer extends MinecraftServer {
        private final ManifestData manifest;
        private final int limit;
        private final SampleLogger tickLogger = new LocalSampleLogger(1);
        private volatile boolean done;
        private volatile Exception failure;

        VerifyServer(
            Thread thread,
            LevelStorageSource.LevelStorageAccess storageAccess,
            PackRepository packRepository,
            WorldStem worldStem,
            DataFixer dataFixer,
            Services services,
            ChunkProgressListenerFactory progressFactory,
            ManifestData manifest,
            int limit
        ) {
            super(thread, storageAccess, packRepository, worldStem, Proxy.NO_PROXY, dataFixer, services, progressFactory);
            this.manifest = manifest;
            this.limit = limit;
        }

        @Override
        protected boolean initServer() {
            try {
                this.setPlayerList(new PlayerList(this, this.registries(), this.playerDataStorage, 0) {
                });
                this.loadLevel();
                verify();
                return true;
            } catch (Exception e) {
                this.failure = e;
                return true;
            } finally {
                this.done = true;
                this.halt(false);
            }
        }

        private void waitUntilDone() throws InterruptedException {
            while (!this.done && this.failure == null) {
                Thread.sleep(50L);
            }
        }

        private void verify() {
            ServerLevel level = this.overworld();
            HolderGetter<Structure> structures = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            ChunkGeneratorStructureState state = level.getChunkSource().getGeneratorState();
            int checked = 0;
            int present = 0;
            int notPresent = 0;
            int notPlacement = 0;
            int outposts = 0;
            int mansions = 0;
            for (ManifestStructure row : manifest.structures) {
                if (limit > 0 && checked >= limit) {
                    break;
                }
                manifest.checkedStructureLineIndexes.add(row.lineIndex);
                Holder.Reference<Structure> holder = row.type.equals("woodland_mansion")
                    ? structures.getOrThrow(BuiltinStructures.WOODLAND_MANSION)
                    : structures.getOrThrow(BuiltinStructures.PILLAGER_OUTPOST);
                boolean placementMatched = false;
                boolean startPresent = false;
                for (StructurePlacement placement : state.getPlacementsForStructure(holder)) {
                    if (!placement.isStructureChunk(state, row.chunkX, row.chunkZ)) {
                        continue;
                    }
                    placementMatched = true;
                    StructureCheckResult result = level.structureManager()
                        .checkStructurePresence(new ChunkPos(row.chunkX, row.chunkZ), holder.value(), placement, false);
                    if (result != StructureCheckResult.START_NOT_PRESENT) {
                        startPresent = true;
                        break;
                    }
                }
                checked++;
                if (row.type.equals("woodland_mansion")) mansions++;
                if (row.type.equals("pillager_outpost")) outposts++;
                if (!placementMatched) {
                    notPlacement++;
                    System.out.printf("MISS placement %-17s chunk=(%d,%d) locate=(%d,%d)%n", row.type, row.chunkX, row.chunkZ, row.x, row.z);
                } else if (!startPresent) {
                    notPresent++;
                    System.out.printf("MISS start     %-17s chunk=(%d,%d) locate=(%d,%d)%n", row.type, row.chunkX, row.chunkZ, row.x, row.z);
                } else {
                    present++;
                    manifest.validStructureLineIndexes.add(row.lineIndex);
                    if (row.type.equals("pillager_outpost")) {
                        OutpostResources resources = findGeneratedOutpostPumpkins(level, holder.value(), row);
                        String corrected = replaceIntField(
                            manifest.lines.get(row.lineIndex), "resource_count", resources.count()
                        );
                        if (resources.nearest() != null) {
                            corrected = replaceIntField(corrected, "x", resources.nearest().getX());
                            corrected = replaceIntField(corrected, "z", resources.nearest().getZ());
                            corrected = replaceIntField(corrected, "surface_y", resources.nearest().getY());
                        }
                        manifest.replacementLines.put(
                            row.lineIndex,
                            corrected
                        );
                        System.out.printf("RESOURCE %-17s chunk=(%d,%d) carved_pumpkins=%d nearest=%s%n",
                            row.type, row.chunkX, row.chunkZ, resources.count(), resources.nearest());
                    }
                }
            }
            System.out.printf("manifest structure verification: checked=%d present=%d missing_start=%d missing_placement=%d outposts=%d mansions=%d%n",
                checked, present, notPresent, notPlacement, outposts, mansions);
        }

        private static OutpostResources findGeneratedOutpostPumpkins(ServerLevel level, Structure structure, ManifestStructure row) {
            ChunkAccess startChunk = level.getChunk(row.chunkX, row.chunkZ, ChunkStatus.FULL, true);
            StructureStart start = startChunk.getStartForStructure(structure);
            if (start == null || !start.isValid()) {
                return new OutpostResources(0, null);
            }

            BoundingBox box = start.getBoundingBox();
            int margin = 8;
            int minX = box.minX() - margin;
            int minY = Math.max(level.getMinY(), box.minY() - margin);
            int minZ = box.minZ() - margin;
            int maxX = box.maxX() + margin;
            int maxY = Math.min(level.getMaxY() - 1, box.maxY() + margin);
            int maxZ = box.maxZ() + margin;
            for (int cz = SectionPos.blockToSectionCoord(minZ); cz <= SectionPos.blockToSectionCoord(maxZ); ++cz) {
                for (int cx = SectionPos.blockToSectionCoord(minX); cx <= SectionPos.blockToSectionCoord(maxX); ++cx) {
                    level.getChunk(cx, cz, ChunkStatus.FULL, true);
                }
            }

            int count = 0;
            BlockPos nearest = null;
            long nearestDistance = Long.MAX_VALUE;
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            for (int y = minY; y <= maxY; ++y) {
                for (int z = minZ; z <= maxZ; ++z) {
                    for (int x = minX; x <= maxX; ++x) {
                        if (level.getBlockState(pos.set(x, y, z)).is(Blocks.CARVED_PUMPKIN)) {
                            count++;
                            long dx = x - (long)row.x;
                            long dz = z - (long)row.z;
                            long distance = dx * dx + dz * dz;
                            if (distance < nearestDistance) {
                                nearestDistance = distance;
                                nearest = pos.immutable();
                            }
                        }
                    }
                }
            }
            return new OutpostResources(count, nearest);
        }

        private static String replaceIntField(String line, String key, int value) {
            String marker = "\"" + key + "\":";
            int start = line.indexOf(marker);
            if (start < 0) {
                int close = line.lastIndexOf('}');
                return close < 0 ? line : line.substring(0, close) + ",\"" + key + "\":" + value + line.substring(close);
            }
            start += marker.length();
            int end = start;
            if (end < line.length() && line.charAt(end) == '-') {
                end++;
            }
            while (end < line.length() && Character.isDigit(line.charAt(end))) {
                end++;
            }
            return line.substring(0, start) + value + line.substring(end);
        }

        private record OutpostResources(int count, BlockPos nearest) {
        }

        @Override public boolean isReady() { return true; }
        @Override public int getOperatorUserPermissionLevel() { return 4; }
        @Override public int getFunctionCompilationLevel() { return 2; }
        @Override public boolean shouldRconBroadcast() { return false; }
        @Override protected SampleLogger getTickTimeLogger() { return this.tickLogger; }
        @Override public boolean isTickTimeLoggingEnabled() { return false; }
        @Override public net.minecraft.SystemReport fillServerSystemReport(net.minecraft.SystemReport report) {
            report.setDetail("Type", () -> "MCMacro manifest structure verifier");
            return report;
        }
        @Override public boolean isDedicatedServer() { return false; }
        @Override public int getRateLimitPacketsPerSecond() { return 0; }
        @Override public boolean isEpollEnabled() { return false; }
        @Override public boolean isCommandBlockEnabled() { return true; }
        @Override public boolean isPublished() { return false; }
        @Override public boolean shouldInformAdmins() { return false; }
        @Override public boolean isSingleplayerOwner(GameProfile profile) { return false; }
    }

    private static final class ManifestData {
        long seed;
        final List<String> lines = new ArrayList<>();
        final List<ManifestStructure> structures = new ArrayList<>();
        final List<Integer> structureLineIndexes = new ArrayList<>();
        final Set<Integer> checkedStructureLineIndexes = new HashSet<>();
        final Set<Integer> validStructureLineIndexes = new HashSet<>();
        final Map<Integer, String> replacementLines = new HashMap<>();

        void writeFiltered(Path path) throws IOException {
            if (path.getParent() != null) {
                Files.createDirectories(path.getParent());
            }
            List<String> out = new ArrayList<>(lines.size());
            int dropped = 0;
            for (int i = 0; i < lines.size(); ++i) {
                boolean isStructureLine = structureLineIndexes.contains(i);
                if (!isStructureLine || !checkedStructureLineIndexes.contains(i) || validStructureLineIndexes.contains(i)) {
                    out.add(replacementLines.getOrDefault(i, lines.get(i)));
                } else {
                    dropped++;
                }
            }
            Files.write(path, out);
            System.out.printf("filtered manifest written: %s kept_lines=%d dropped_structure_rows=%d%n",
                path, out.size(), dropped);
        }
    }

    private record ManifestStructure(String type, int chunkX, int chunkZ, int x, int z, int lineIndex) {
    }

    private static final class Options {
        Path manifest = Paths.get("../MCMacro/seed_manifest.jsonl");
        Path runDir = Paths.get("run_mcmacro_manifest_verify");
        Path filteredOut;
        long seed;
        boolean seedSet;
        boolean help;
        int limit = 0;

        static Options parse(String[] args) {
            Options options = new Options();
            for (int i = 0; i < args.length; ++i) {
                switch (args[i]) {
                    case "--help", "-h" -> options.help = true;
                    case "--manifest" -> options.manifest = Paths.get(require(args, ++i, "--manifest"));
                    case "--run-dir" -> options.runDir = Paths.get(require(args, ++i, "--run-dir"));
                    case "--out-filtered" -> options.filteredOut = Paths.get(require(args, ++i, "--out-filtered"));
                    case "--seed" -> {
                        options.seed = Long.parseLong(require(args, ++i, "--seed"));
                        options.seedSet = true;
                    }
                    case "--limit" -> options.limit = Integer.parseInt(require(args, ++i, "--limit"));
                    default -> throw new IllegalArgumentException("unknown option: " + args[i]);
                }
            }
            return options;
        }

        static void printUsage() {
            System.out.println("Usage: gradlew verifyMCMacroSeedManifestStructures -PmcmacroManifest=../MCMacro/ice_spikes_seed_manifest.jsonl");
        }

        private static String require(String[] args, int index, String option) {
            if (index >= args.length) {
                throw new IllegalArgumentException(option + " requires a value");
            }
            return args[index];
        }
    }
}
