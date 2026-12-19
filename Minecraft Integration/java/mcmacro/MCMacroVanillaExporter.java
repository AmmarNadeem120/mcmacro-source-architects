package mcmacro;

import com.mojang.authlib.GameProfile;
import com.mojang.authlib.yggdrasil.YggdrasilAuthenticationService;
import com.mojang.datafixers.util.Pair;
import com.mojang.datafixers.DataFixer;
import com.mojang.serialization.Dynamic;
import com.mojang.serialization.Lifecycle;
import java.io.File;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.net.Proxy;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.ArrayDeque;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.PriorityQueue;
import java.util.Set;
import java.util.TreeSet;
import java.util.UUID;
import java.util.concurrent.Executor;
import java.util.function.BooleanSupplier;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.annotation.Nullable;
import net.minecraft.CrashReport;
import net.minecraft.SharedConstants;
import net.minecraft.Util;
import net.minecraft.commands.Commands;
import net.minecraft.core.BlockPos;
import net.minecraft.core.Direction;
import net.minecraft.core.Holder;
import net.minecraft.core.HolderGetter;
import net.minecraft.core.HolderSet;
import net.minecraft.core.Registry;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.SectionPos;
import net.minecraft.core.Vec3i;
import net.minecraft.core.registries.Registries;
import net.minecraft.nbt.CompoundTag;
import net.minecraft.nbt.DoubleTag;
import net.minecraft.nbt.FloatTag;
import net.minecraft.nbt.IntArrayTag;
import net.minecraft.nbt.ListTag;
import net.minecraft.nbt.NbtIo;
import net.minecraft.nbt.NbtUtils;
import net.minecraft.server.MinecraftServer;
import net.minecraft.server.Bootstrap;
import net.minecraft.server.Services;
import net.minecraft.server.WorldLoader;
import net.minecraft.server.WorldStem;
import net.minecraft.server.dedicated.DedicatedServerProperties;
import net.minecraft.server.dedicated.DedicatedServerSettings;
import net.minecraft.server.level.ServerLevel;
import net.minecraft.server.level.progress.LoggerChunkProgressListener;
import net.minecraft.server.level.progress.ChunkProgressListenerFactory;
import net.minecraft.server.packs.repository.PackRepository;
import net.minecraft.server.packs.repository.ServerPacksSource;
import net.minecraft.server.players.PlayerList;
import net.minecraft.tags.BlockTags;
import net.minecraft.util.datafix.DataFixers;
import net.minecraft.util.debugchart.LocalSampleLogger;
import net.minecraft.util.debugchart.SampleLogger;
import net.minecraft.world.flag.FeatureFlags;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.EntitySpawnReason;
import net.minecraft.world.entity.EntityType;
import net.minecraft.world.level.GameRules;
import net.minecraft.world.level.GameType;
import net.minecraft.world.level.Level;
import net.minecraft.world.level.LevelSettings;
import net.minecraft.world.level.WorldDataConfiguration;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.Blocks;
import net.minecraft.world.level.block.DoorBlock;
import net.minecraft.world.level.block.WallTorchBlock;
import net.minecraft.world.level.block.entity.BlockEntity;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.level.biome.Biome;
import net.minecraft.world.level.biome.Biomes;
import net.minecraft.world.level.chunk.status.ChunkStatus;
import net.minecraft.world.level.dimension.LevelStem;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.levelgen.WorldDimensions;
import net.minecraft.world.level.levelgen.WorldOptions;
import net.minecraft.world.level.levelgen.presets.WorldPresets;
import net.minecraft.world.level.levelgen.structure.BuiltinStructures;
import net.minecraft.world.level.levelgen.structure.Structure;
import net.minecraft.world.level.levelgen.structure.templatesystem.StructureTemplate;
import net.minecraft.world.level.storage.LevelStorageSource;
import net.minecraft.world.level.storage.PrimaryLevelData;
import net.minecraft.world.level.storage.WorldData;
import net.minecraft.world.entity.boss.enderdragon.phases.EnderDragonPhase;

public class MCMacroVanillaExporter {
    private static final int DEFAULT_SEARCH_RADIUS_CHUNKS = 2048;
    private static final BlockPos END_SPAWN_PLATFORM_ORIGIN = new BlockPos(100, 49, 0);
    private static final int END_MAIN_SURFACE_MIN_Y = 34;
    private static final int END_MAIN_SURFACE_MAX_Y = 124;
    private static final int END_EXPOSED_SURFACE_MIN_Y = 16;
    private static final int END_ACCUMULATION_MAX_Y = 160;
    private static final int END_PROFILE_MIN_XZ = -112;
    private static final int END_PROFILE_MAX_XZ = 111;
    private static final int LONG_TERM_FOOTPRINT_CHUNKS = 32;
    private static final int LONG_TERM_FOOTPRINT_BLOCKS = LONG_TERM_FOOTPRINT_CHUNKS * 16;
    private static final int LONG_TERM_SOURCE_HALO_CHUNKS = 4;
    private static final Map<Long, Integer> END_GROUND_Y_CACHE = new HashMap<>();

    public static void main(String[] args) throws Exception {
        Options options = Options.parse(args);
        Files.createDirectories(options.outDir);
        Files.createDirectories(options.runDir);
        writeServerFiles(options);

        SharedConstants.tryDetectVersion();
        CrashReport.preload();
        Bootstrap.bootStrap();
        Bootstrap.validate();
        Util.startTimerHackThread();

        DedicatedServerSettings settings = new DedicatedServerSettings(options.runDir.resolve("server.properties"));
        settings.forceSave();
        Services services = Services.create(new YggdrasilAuthenticationService(Proxy.NO_PROXY), new File("."));
        LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(options.runDir);
        LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess(options.worldName);
        PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
        WorldStem worldStem = loadWorldStem(settings.getProperties(), packRepository);
        RegistryAccess.Frozen registryAccess = worldStem.registries().compositeAccess();
        WorldData worldData = worldStem.worldData();
        storageAccess.saveDataTag(registryAccess, worldData);

        HeadlessExportServer server = MinecraftServer.spin(thread -> new HeadlessExportServer(
            thread,
            storageAccess,
            packRepository,
            worldStem,
            DataFixers.getDataFixer(),
            services,
            LoggerChunkProgressListener::createFromGameruleRadius,
            options
        ));
        server.waitUntilExported();
        if (server.failure != null) {
            throw server.failure;
        }
    }

    private static WorldStem loadWorldStem(DedicatedServerProperties properties, PackRepository packRepository) throws Exception {
        WorldLoader.InitConfig initConfig = loadOrCreateConfig(properties, packRepository);
        return Util.<WorldStem>blockUntilDone(background -> WorldLoader.load(
            initConfig,
            context -> {
                Registry<LevelStem> levelStemRegistry = context.datapackDimensions().lookupOrThrow(Registries.LEVEL_STEM);
                LevelSettings levelSettings = new LevelSettings(
                    properties.levelName,
                    properties.gamemode,
                    properties.hardcore,
                    properties.difficulty,
                    true,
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

    private static WorldLoader.InitConfig loadOrCreateConfig(DedicatedServerProperties properties, PackRepository packRepository) {
        WorldDataConfiguration dataConfig = new WorldDataConfiguration(properties.initialDataPackConfiguration, FeatureFlags.DEFAULT_FLAGS);
        WorldLoader.PackConfig packConfig = new WorldLoader.PackConfig(packRepository, dataConfig, false, true);
        return new WorldLoader.InitConfig(packConfig, Commands.CommandSelection.DEDICATED, properties.functionPermissionLevel);
    }

    private static void writeServerFiles(Options options) throws IOException {
        Files.writeString(options.runDir.resolve("eula.txt"), "eula=true\n");
        String props = ""
            + "level-name=" + options.worldName + "\n"
            + "level-seed=" + options.seed + "\n"
            + "generate-structures=true\n"
            + "gamemode=creative\n"
            + "difficulty=normal\n"
            + "online-mode=false\n"
            + "spawn-monsters=true\n"
            + "server-port=0\n"
            + "view-distance=10\n"
            + "simulation-distance=10\n"
            + "enable-command-block=true\n"
            + "pause-when-empty-seconds=0\n";
        Files.writeString(options.runDir.resolve("server.properties"), props);
    }

    private static final class HeadlessExportServer extends MinecraftServer {
        private final Options options;
        private volatile boolean exported;
        private volatile Exception failure;
        private final SampleLogger tickLogger = new LocalSampleLogger(1);
        @Nullable
        private BlockState[] baseStateCache;
        @Nullable
        private ServerLevel baseStateCacheLevel;
        @Nullable
        private BlockPos baseStateCacheMin;
        @Nullable
        private Vec3i baseStateCacheSize;
        private final List<PendingWorldReplay> pendingWorldReplays = new ArrayList<>();

        HeadlessExportServer(
            Thread thread,
            LevelStorageSource.LevelStorageAccess storageAccess,
            PackRepository packRepository,
            WorldStem worldStem,
            DataFixer dataFixer,
            Services services,
            ChunkProgressListenerFactory progressFactory,
            Options options
        ) {
            super(thread, storageAccess, packRepository, worldStem, Proxy.NO_PROXY, dataFixer, services, progressFactory);
            this.options = options;
        }

        @Override
        protected boolean initServer() {
            try {
                this.setPlayerList(new PlayerList(this, this.registries(), this.playerDataStorage, 0) {
                });
                this.loadLevel();
                exportAll();
                this.saveAllChunks(false, true, false);
                return true;
            } catch (Exception e) {
                this.failure = e;
                return true;
            } finally {
                this.exported = true;
                this.halt(false);
            }
        }

        private void waitUntilExported() throws InterruptedException {
            while (!this.exported && this.failure == null) {
                Thread.sleep(50L);
            }
        }

        private void exportAll() throws IOException {
            ServerLevel overworld = this.overworld();
            List<String> manifest = new ArrayList<>();
            List<RouteReplayMoment> routeMoments = loadRouteReplayMoments();
            if (this.options.includes("outpost")) {
                exportStructure(overworld, BuiltinStructures.PILLAGER_OUTPOST, "vanilla_outpost", 224, 144, 224, manifest);
                writeManifest(manifest);
            }
            if (this.options.includes("mansion")) {
                exportStructure(overworld, BuiltinStructures.WOODLAND_MANSION, "vanilla_mansion", 288, 176, 288, manifest);
                writeManifest(manifest);
            }
            if (this.options.includes("stronghold")) {
                if (routeMoments.isEmpty()) {
                    if (this.options.strongholdPortal != null) {
                        exportStrongholdAtPortal(overworld, this.options.strongholdPortal, manifest);
                    } else {
                        exportStructure(overworld, BuiltinStructures.STRONGHOLD, "vanilla_stronghold", 256, 160, 256, manifest);
                    }
                }
                writeManifest(manifest);
            }
            if (this.options.includes("snowfield")) {
                exportSnowfield(overworld, manifest);
                writeManifest(manifest);
            }
            if (this.options.includes("longterm")) {
                exportLongTermWorld(overworld, manifest);
                writeManifest(manifest);
            }
            if (this.options.includes("far-future")) {
                exportFarFutureWorld(overworld, manifest);
                writeManifest(manifest);
            }

            if (!routeMoments.isEmpty()) {
                exportRouteReplayMoments(overworld, routeMoments, manifest);
                writeManifest(manifest);
            }

            ServerLevel end = this.getLevel(Level.END);
            if (end != null && (this.options.includes("end")
                || this.options.includes("end-clutter")
                || this.options.includes("end-crystal-intermediate"))) {
                END_GROUND_Y_CACHE.clear();
                exportVolume(end, new BlockPos(-144, 0, -144), new Vec3i(288, 192, 288), "vanilla_end_island", manifest);
                writeManifest(manifest);
            }

            if (this.options.writeWorld) {
                writeWorldWriterManifest(applyPendingWorldReplays());
            }
            writeManifest(manifest);
            Files.writeString(
                this.options.outDir.resolve("README.txt"),
                "Generated by MCP Reborn vanilla worldgen. These .nbt files are exact StructureTemplate captures from a real generated server world.\n"
                    + "WorldEdit note: End schematics are large vertical volumes and are offset so //paste anchors near the island center surface. Paste them from a normal build height, not from a high spectator/camera position.\n"
                    + "World folder: " + this.options.runDir.resolve(this.options.worldName).toAbsolutePath() + "\n"
                    + "World writer: " + (this.options.writeWorld ? "enabled; replay mutations were applied to the saved world folder above.\n" : "disabled; pass -PmcmacroWriteWorld=true to apply replay mutations to the saved world folder.\n")
                    + "Seed: " + this.options.seed + "\n"
            );
        }

        /**
         * Builds two deliberately extreme but mechanically grounded surface
         * scars for video capture. Each core is exactly 32 x 32 chunks. The
         * mutations never reach the underground stronghold or portal room.
         */
        private void exportLongTermWorld(ServerLevel level, List<String> manifest) throws IOException {
            if (!this.options.writeWorld) {
                throw new IOException("The longterm export is a world mutation; pass --write-world");
            }
            if (this.options.strongholdPortal == null) {
                throw new IOException("The longterm export requires the verified stronghold portal coordinates");
            }

            BlockPos spawn = level.getSharedSpawnPos();
            BlockPos portal = this.options.strongholdPortal;
            int spawnMinX = centeredFootprintMin(spawn.getX());
            int spawnMinZ = centeredFootprintMin(spawn.getZ());
            int portalMinX = centeredFootprintMin(portal.getX());
            int portalMinZ = centeredFootprintMin(portal.getZ());
            BlockPos village = findNearestVillage(level, spawn);
            int villageMinX = centeredFootprintMin(village.getX());
            int villageMinZ = centeredFootprintMin(village.getZ());

            Mutations spawnWear = makeSpawnEndermanWear(level, spawnMinX, spawnMinZ);
            Mutations portalWear = makePortalSurfaceWear(level, portalMinX, portalMinZ);
            Mutations villageWear = makeVillageEndermanWear(level, villageMinX, villageMinZ);
            this.pendingWorldReplays.add(new PendingWorldReplay(level, "longterm_spawn_enderman", spawnWear));
            this.pendingWorldReplays.add(new PendingWorldReplay(level, "longterm_portal_surface", portalWear));
            this.pendingWorldReplays.add(new PendingWorldReplay(level, "longterm_village_enderman", villageWear));

            manifest.add("  {\"name\":\"longterm_spawn_enderman\",\"kind\":\"long_term_world_effect\""
                + ",\"dimension\":\"minecraft:overworld\",\"center\":[" + spawn.getX() + "," + spawn.getY() + "," + spawn.getZ() + "]"
                + ",\"min\":[" + spawnMinX + "," + level.getMinY() + "," + spawnMinZ + "]"
                + ",\"footprint_chunks\":[32,32],\"blocks_queued\":" + spawnWear.blocks.size()
                + ",\"method\":\"surface blocks restricted to minecraft:enderman_holdable and relocated one-for-one between dry columns; water excluded\"}");
            manifest.add("  {\"name\":\"longterm_portal_surface\",\"kind\":\"long_term_world_effect\""
                + ",\"dimension\":\"minecraft:overworld\",\"portal\":[" + portal.getX() + "," + portal.getY() + "," + portal.getZ() + "]"
                + ",\"min\":[" + portalMinX + "," + level.getMinY() + "," + portalMinZ + "]"
                + ",\"footprint_chunks\":[32,32],\"creeper_craters\":2600,\"blocks_queued\":" + portalWear.blocks.size()
                + ",\"method\":\"overlapping surface-limited creeper bowls plus one-for-one imports from a four-chunk biome halo onto dry columns only\"}");
            manifest.add("  {\"name\":\"longterm_village_enderman\",\"kind\":\"long_term_world_effect\""
                + ",\"dimension\":\"minecraft:overworld\",\"nearest_village_to_spawn\":[" + village.getX() + "," + village.getY() + "," + village.getZ() + "]"
                + ",\"min\":[" + villageMinX + "," + level.getMinY() + "," + villageMinZ + "]"
                + ",\"footprint_chunks\":[32,32],\"blocks_queued\":" + villageWear.blocks.size()
                + ",\"method\":\"surface blocks restricted to minecraft:enderman_holdable and relocated one-for-one between dry columns around the nearest village; water excluded\"}");
        }

        private BlockPos findNearestVillage(ServerLevel level, BlockPos origin) throws IOException {
            HolderGetter<Structure> structures = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            Holder.Reference<Structure> plains = structures.getOrThrow(BuiltinStructures.VILLAGE_PLAINS);
            Holder.Reference<Structure> desert = structures.getOrThrow(BuiltinStructures.VILLAGE_DESERT);
            Holder.Reference<Structure> savanna = structures.getOrThrow(BuiltinStructures.VILLAGE_SAVANNA);
            Holder.Reference<Structure> snowy = structures.getOrThrow(BuiltinStructures.VILLAGE_SNOWY);
            Holder.Reference<Structure> taiga = structures.getOrThrow(BuiltinStructures.VILLAGE_TAIGA);
            var foundPair = level.getChunkSource().getGenerator().findNearestMapStructure(
                level, HolderSet.direct(plains, desert, savanna, snowy, taiga),
                origin, this.options.searchRadiusChunks, false
            );
            if (foundPair == null) {
                throw new IOException("Could not locate a village within " + this.options.searchRadiusChunks + " chunks of spawn");
            }
            BlockPos found = foundPair.getFirst();
            forceChunk(level, found);
            int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE, found.getX(), found.getZ());
            BlockPos result = new BlockPos(found.getX(), surfaceY, found.getZ());
            System.out.println("Nearest village to spawn located at " + result);
            return result;
        }

        /**
         * A separate, much later snapshot: blocks from the surrounding biome
         * halo cover the full 32 x 32 chunk stronghold core, but low-frequency
         * density variation leaves natural gaps, clusters, and short stacks.
         */
        private void exportFarFutureWorld(ServerLevel level, List<String> manifest) throws IOException {
            if (!this.options.writeWorld) {
                throw new IOException("The far-future export is a world mutation; pass --write-world");
            }
            if (this.options.strongholdPortal == null) {
                throw new IOException("The far-future export requires the verified stronghold portal coordinates");
            }

            BlockPos portal = this.options.strongholdPortal;
            // For the production seed these anchors come from the exported
            // macro-biome manifest and sit inside broad biome clusters, rather
            // than on the tiny coastal patches returned by a nearest-to-spawn
            // lookup. Other seeds fall back to spawn-based discovery.
            BlockPos desertSearchOrigin = this.options.seed == -535646876083114041L
                ? new BlockPos(6977, 64, 2330) : level.getSharedSpawnPos();
            BlockPos plainsSearchOrigin = this.options.seed == -535646876083114041L
                ? new BlockPos(-1023, 64, 1330) : level.getSharedSpawnPos();
            BlockPos desert = findBiomeSurface(level, Biomes.DESERT, desertSearchOrigin, "desert");
            BlockPos plains = findBiomeSurface(level, Biomes.PLAINS, plainsSearchOrigin, "plains");

            FarFutureRegion strongholdRegion = makeFarFutureRegion(
                level, portal, "far_future_stronghold_enderman", 0x4641524655545552L,
                "snowy stronghold surface"
            );
            FarFutureRegion desertRegion = makeFarFutureRegion(
                level, desert, "far_future_desert_enderman", 0x4445534552544C59L,
                "desert surface"
            );
            FarFutureRegion plainsRegion = makeFarFutureRegion(
                level, plains, "far_future_plains_enderman", 0x504C41494E534C59L,
                "plains surface"
            );

            this.pendingWorldReplays.add(new PendingWorldReplay(level, strongholdRegion.name, strongholdRegion.mutations));
            this.pendingWorldReplays.add(new PendingWorldReplay(level, desertRegion.name, desertRegion.mutations));
            this.pendingWorldReplays.add(new PendingWorldReplay(level, plainsRegion.name, plainsRegion.mutations));

            manifest.add(farFutureManifest(strongholdRegion, "portal", portal));
            manifest.add(farFutureManifest(desertRegion, "biome_center", desert));
            manifest.add(farFutureManifest(plainsRegion, "biome_center", plains));
        }

        private BlockPos findBiomeSurface(
            ServerLevel level, net.minecraft.resources.ResourceKey<Biome> biomeKey,
            BlockPos origin, String label
        ) throws IOException {
            Pair<BlockPos, Holder<Biome>> foundPair = level.findClosestBiome3d(
                biome -> biome.is(biomeKey),
                origin,
                this.options.searchRadiusChunks * 16,
                32,
                64
            );
            if (foundPair == null) {
                throw new IOException("Could not locate a " + label + " biome within "
                    + this.options.searchRadiusChunks + " chunks");
            }
            BlockPos sample = foundPair.getFirst();
            forceChunk(level, sample);
            BlockPos result = new BlockPos(
                sample.getX(),
                level.getHeight(Heightmap.Types.WORLD_SURFACE, sample.getX(), sample.getZ()),
                sample.getZ()
            );
            System.out.println("Far-future " + label + " region centered at " + result);
            return result;
        }

        private FarFutureRegion makeFarFutureRegion(
            ServerLevel level, BlockPos center, String name, long salt, String label
        ) {
            int minX = centeredFootprintMin(center.getX());
            int minZ = centeredFootprintMin(center.getZ());
            final int size = LONG_TERM_FOOTPRINT_BLOCKS;
            final int halo = LONG_TERM_SOURCE_HALO_CHUNKS * 16;
            forceChunks(level, new BlockPos(minX - halo, 0, minZ - halo), new Vec3i(size + 2 * halo, 1, size + 2 * halo));

            Footprint core = new Footprint(minX, minZ, size);
            List<MovedBlock> sources = collectMovableSurfaceBlocks(
                level, minX - halo, minZ - halo, size + 2 * halo, 5, core
            );
            List<SurfaceColumn> destinations = collectDrySurfaceColumns(level, minX, minZ, size);
            java.util.Random sourceRandom = new java.util.Random(this.options.seed ^ salt);
            java.util.Random layoutRandom = new java.util.Random(this.options.seed ^ salt ^ 0x524F5547484C4159L);
            Collections.shuffle(sources, sourceRandom);

            List<BlockPos> placements = new ArrayList<>();
            int coveredColumns = 0;
            int stackedColumns = 0;
            for (SurfaceColumn destination : destinations) {
                // Broad waves vary slowly across the map; per-column rolls keep
                // their edges ragged instead of forming visible noise bands.
                double wave = 0.5
                    + 0.17 * Math.sin(destination.x * 0.041 + destination.z * 0.013)
                    + 0.16 * Math.sin(destination.z * 0.033 - destination.x * 0.009)
                    + 0.09 * Math.sin((destination.x + destination.z) * 0.071);
                wave = Math.max(0.0, Math.min(1.0, wave));
                double emptyChance = 0.16 + 0.22 * (1.0 - wave);
                if (layoutRandom.nextDouble() < emptyChance) {
                    continue;
                }

                int height = 1;
                if (layoutRandom.nextDouble() < 0.18 + 0.27 * wave) {
                    height++;
                }
                if (layoutRandom.nextDouble() < 0.03 + 0.10 * wave) {
                    height++;
                }
                coveredColumns++;
                if (height > 1) {
                    stackedColumns++;
                }
                for (int dy = 1; dy <= height; dy++) {
                    placements.add(new BlockPos(destination.x, destination.surfaceY + dy, destination.z));
                }
            }

            int movedCount = Math.min(sources.size(), placements.size());
            Mutations result = new Mutations("far-future " + label
                + ": rough biome-wide Enderman redistribution with dry gaps, clusters, and short stacks across 32x32 chunks");
            for (int i = 0; i < movedCount; i++) {
                result.set(sources.get(i).pos, Blocks.AIR.defaultBlockState());
            }
            for (int i = 0; i < movedCount; i++) {
                result.set(placements.get(i), sources.get(i).state);
            }

            System.out.println("Far-future " + label + ": " + movedCount + " Enderman-holdable blocks across "
                + coveredColumns + " of " + destinations.size() + " dry columns; " + stackedColumns + " columns stacked");
            return new FarFutureRegion(
                name, label, center, minX, minZ, destinations.size(), coveredColumns,
                stackedColumns, movedCount, result
            );
        }

        private String farFutureManifest(FarFutureRegion region, String anchorName, BlockPos anchor) {
            return "  {\"name\":\"" + region.name + "\",\"kind\":\"far_future_world_effect\""
                + ",\"dimension\":\"minecraft:overworld\",\"region\":\"" + region.label + "\""
                + ",\"" + anchorName + "\":[" + anchor.getX() + "," + anchor.getY() + "," + anchor.getZ() + "]"
                + ",\"min\":[" + region.minX + ",-64," + region.minZ + "]"
                + ",\"footprint_chunks\":[32,32],\"non_water_columns\":" + region.nonWaterColumns
                + ",\"covered_columns\":" + region.coveredColumns + ",\"stacked_columns\":" + region.stackedColumns
                + ",\"blocks_relocated\":" + region.blocksRelocated + ",\"blocks_queued\":" + region.mutations.blocks.size()
                + ",\"source_halo_chunks\":4,\"method\":\"real nearby minecraft:enderman_holdable blocks distributed with correlated gaps, clusters, and one-to-three-block stacks; water excluded\"}";
        }

        private List<SurfaceColumn> collectDrySurfaceColumns(ServerLevel level, int minX, int minZ, int size) {
            List<SurfaceColumn> columns = new ArrayList<>();
            BlockPos.MutableBlockPos cursor = new BlockPos.MutableBlockPos();
            for (int z = minZ; z < minZ + size; z++) {
                for (int x = minX; x < minX + size; x++) {
                    int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z) - 1;
                    cursor.set(x, surfaceY, z);
                    if (level.getFluidState(cursor).isEmpty()) {
                        columns.add(new SurfaceColumn(x, surfaceY, z));
                    }
                }
            }
            return columns;
        }

        private int centeredFootprintMin(int blockCoordinate) {
            int centerChunk = SectionPos.blockToSectionCoord(blockCoordinate);
            return (centerChunk - LONG_TERM_FOOTPRINT_CHUNKS / 2) * 16;
        }

        private Mutations makeSpawnEndermanWear(ServerLevel level, int minX, int minZ) {
            final int size = LONG_TERM_FOOTPRINT_BLOCKS;
            forceChunks(level, new BlockPos(minX, 0, minZ), new Vec3i(size, 1, size));
            List<MovedBlock> sources = collectMovableSurfaceBlocks(level, minX, minZ, size, 5, null);
            java.util.Random random = new java.util.Random(this.options.seed ^ 0x4E4445524D414E4CL);
            Collections.shuffle(sources, random);
            if (sources.size() > 240_000) {
                sources = new ArrayList<>(sources.subList(0, 240_000));
            }

            Mutations result = new Mutations("billions-of-years spawn scar: extreme one-for-one Enderman surface redistribution across 32x32 chunks, with water destinations excluded");
            for (MovedBlock moved : sources) {
                result.set(moved.pos, Blocks.AIR.defaultBlockState());
            }
            scatterMovedBlocks(level, result, sources, minX, minZ, size, random);
            System.out.println("Long-term spawn zone: " + sources.size() + " Enderman-holdable blocks relocated");
            return result;
        }

        private Mutations makeVillageEndermanWear(ServerLevel level, int minX, int minZ) {
            final int size = LONG_TERM_FOOTPRINT_BLOCKS;
            forceChunks(level, new BlockPos(minX, 0, minZ), new Vec3i(size, 1, size));
            List<MovedBlock> sources = collectMovableSurfaceBlocks(level, minX, minZ, size, 5, null);
            java.util.Random random = new java.util.Random(this.options.seed ^ 0x56494C4C4147454CL);
            Collections.shuffle(sources, random);
            if (sources.size() > 240_000) {
                sources = new ArrayList<>(sources.subList(0, 240_000));
            }

            Mutations result = new Mutations("billions-of-years village scar: extreme one-for-one Enderman surface redistribution across 32x32 chunks, with water excluded");
            for (MovedBlock moved : sources) {
                result.set(moved.pos, Blocks.AIR.defaultBlockState());
            }
            scatterMovedBlocks(level, result, sources, minX, minZ, size, random);
            System.out.println("Long-term village zone: " + sources.size() + " Enderman-holdable blocks relocated");
            return result;
        }

        private Mutations makePortalSurfaceWear(ServerLevel level, int minX, int minZ) {
            final int size = LONG_TERM_FOOTPRINT_BLOCKS;
            final int halo = LONG_TERM_SOURCE_HALO_CHUNKS * 16;
            forceChunks(level, new BlockPos(minX - halo, 0, minZ - halo), new Vec3i(size + 2 * halo, 1, size + 2 * halo));
            java.util.Random random = new java.util.Random(this.options.seed ^ 0x4352454550455253L);
            Mutations result = new Mutations("snowy 12-eye surface after billions of years: dense creeper cratering and imported Enderman blocks");

            // Creeper explosions are represented as noisy surface bowls. They
            // remove only the upper few blocks, so the portal at Y=17 and the
            // stronghold beneath it are never modified.
            for (int i = 0; i < 2600; i++) {
                int cx = minX + 5 + random.nextInt(size - 10);
                int cz = minZ + 5 + random.nextInt(size - 10);
                int radius = 2 + random.nextInt(4);
                carveSurfaceCreeperBowl(level, result, cx, cz, radius, random);
            }

            Footprint core = new Footprint(minX, minZ, size);
            List<MovedBlock> imports = collectMovableSurfaceBlocks(
                level, minX - halo, minZ - halo, size + 2 * halo, 3, core
            );
            Collections.shuffle(imports, random);
            if (imports.size() > 56_000) {
                imports = new ArrayList<>(imports.subList(0, 56_000));
            }
            for (MovedBlock moved : imports) {
                result.set(moved.pos, Blocks.AIR.defaultBlockState());
            }
            scatterMovedBlocks(level, result, imports, minX, minZ, size, random);
            System.out.println("Long-term portal zone: 2600 creeper craters and " + imports.size()
                + " Enderman-holdable blocks imported from the surrounding biome halo");
            return result;
        }

        private List<MovedBlock> collectMovableSurfaceBlocks(
            ServerLevel level, int minX, int minZ, int size, int depth, @Nullable Footprint excluded
        ) {
            List<MovedBlock> found = new ArrayList<>();
            BlockPos.MutableBlockPos cursor = new BlockPos.MutableBlockPos();
            for (int z = minZ; z < minZ + size; z++) {
                for (int x = minX; x < minX + size; x++) {
                    if (excluded != null && excluded.contains(x, z)) {
                        continue;
                    }
                    int surface = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z) - 1;
                    cursor.set(x, surface, z);
                    if (!level.getFluidState(cursor).isEmpty()) {
                        continue;
                    }
                    for (int y = surface; y >= Math.max(level.getMinY(), surface - depth + 1); y--) {
                        cursor.set(x, y, z);
                        BlockState state = level.getBlockState(cursor);
                        // Full blocks remain visually stable in a static world
                        // save while still obeying vanilla's Enderman tag.
                        if (state.is(BlockTags.ENDERMAN_HOLDABLE)
                            && state.isCollisionShapeFullBlock(level, cursor)) {
                            found.add(new MovedBlock(cursor.immutable(), state));
                        }
                    }
                }
            }
            return found;
        }

        private void scatterMovedBlocks(
            ServerLevel level, Mutations mutations, List<MovedBlock> moved,
            int minX, int minZ, int size, java.util.Random random
        ) {
            List<SurfaceColumn> dryDestinations = collectDrySurfaceColumns(level, minX, minZ, size);
            if (dryDestinations.isEmpty()) {
                return;
            }
            Map<Long, Integer> virtualTops = new HashMap<>();
            for (MovedBlock block : moved) {
                SurfaceColumn destination = dryDestinations.get(random.nextInt(dryDestinations.size()));
                int x = destination.x;
                int z = destination.z;
                long key = columnKey(x, z);
                int top = virtualTops.computeIfAbsent(key, ignored -> modifiedSurfaceTop(level, mutations, x, z));
                int y = Math.min(level.getMaxY() - 2, top + 1);
                mutations.set(new BlockPos(x, y, z), block.state);
                virtualTops.put(key, y);
            }
        }

        private void carveSurfaceCreeperBowl(
            ServerLevel level, Mutations mutations, int centerX, int centerZ,
            int radius, java.util.Random random
        ) {
            for (int dz = -radius; dz <= radius; dz++) {
                for (int dx = -radius; dx <= radius; dx++) {
                    double distance = Math.sqrt(dx * dx + dz * dz);
                    double raggedEdge = radius + (random.nextDouble() - 0.5) * 0.9;
                    if (distance > raggedEdge) {
                        continue;
                    }
                    int x = centerX + dx;
                    int z = centerZ + dz;
                    int top = modifiedSurfaceTop(level, mutations, x, z);
                    int bowlDepth = Math.max(1, (int)Math.round(
                        1.0 + 0.72 * Math.sqrt(Math.max(0.0, radius * radius - distance * distance))
                        + random.nextDouble() * 1.5
                    ));
                    for (int y = top; y > top - bowlDepth && y > level.getMinY(); y--) {
                        mutations.set(new BlockPos(x, y, z), Blocks.AIR.defaultBlockState());
                    }
                }
            }
        }

        private int modifiedSurfaceTop(ServerLevel level, Mutations mutations, int x, int z) {
            int start = Math.min(level.getMaxY() - 1,
                level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z) + 12);
            BlockPos.MutableBlockPos cursor = new BlockPos.MutableBlockPos();
            for (int y = start; y >= level.getMinY(); y--) {
                cursor.set(x, y, z);
                BlockState changed = mutations.blocks.get(cursor);
                BlockState state = changed != null ? changed : level.getBlockState(cursor);
                if (!state.isAir()) {
                    return y;
                }
            }
            return level.getMinY();
        }

        private long columnKey(int x, int z) {
            return ((long)x << 32) ^ (z & 0xFFFFFFFFL);
        }

        private static final class MovedBlock {
            final BlockPos pos;
            final BlockState state;

            MovedBlock(BlockPos pos, BlockState state) {
                this.pos = pos;
                this.state = state;
            }
        }

        private static final class SurfaceColumn {
            final int x;
            final int surfaceY;
            final int z;

            SurfaceColumn(int x, int surfaceY, int z) {
                this.x = x;
                this.surfaceY = surfaceY;
                this.z = z;
            }
        }

        private static final class FarFutureRegion {
            final String name;
            final String label;
            final BlockPos center;
            final int minX;
            final int minZ;
            final int nonWaterColumns;
            final int coveredColumns;
            final int stackedColumns;
            final int blocksRelocated;
            final Mutations mutations;

            FarFutureRegion(
                String name, String label, BlockPos center, int minX, int minZ,
                int nonWaterColumns, int coveredColumns, int stackedColumns,
                int blocksRelocated, Mutations mutations
            ) {
                this.name = name;
                this.label = label;
                this.center = center;
                this.minX = minX;
                this.minZ = minZ;
                this.nonWaterColumns = nonWaterColumns;
                this.coveredColumns = coveredColumns;
                this.stackedColumns = stackedColumns;
                this.blocksRelocated = blocksRelocated;
                this.mutations = mutations;
            }
        }

        private static final class Footprint {
            final int minX;
            final int minZ;
            final int size;

            Footprint(int minX, int minZ, int size) {
                this.minX = minX;
                this.minZ = minZ;
                this.size = size;
            }

            boolean contains(int x, int z) {
                return x >= this.minX && x < this.minX + this.size
                    && z >= this.minZ && z < this.minZ + this.size;
            }
        }

        private void writeManifest(List<String> manifest) throws IOException {
            Files.writeString(this.options.outDir.resolve("vanilla_manifest.json"), "[\n" + String.join(",\n", manifest) + "\n]\n");
        }

        private void exportStructure(
            ServerLevel level,
            net.minecraft.resources.ResourceKey<Structure> structureKey,
            String name,
            int width,
            int height,
            int depth,
            List<String> manifest
        ) throws IOException {
            HolderGetter<Structure> structures = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            Holder.Reference<Structure> structure = structures.getOrThrow(structureKey);
            var foundPair = level.getChunkSource()
                .getGenerator()
                .findNearestMapStructure(level, HolderSet.direct(structure), level.getSharedSpawnPos(), this.options.searchRadiusChunks, false);
            if (foundPair == null) {
                throw new IOException("Could not locate " + structureKey.location() + " within " + this.options.searchRadiusChunks + " chunks");
            }
            BlockPos found = foundPair.getFirst();
            int y = Math.max(level.getMinY(), level.getHeight(Heightmap.Types.WORLD_SURFACE, found.getX(), found.getZ()) - 32);
            BlockPos min = new BlockPos(found.getX() - width / 2, y, found.getZ() - depth / 2);
            exportVolume(level, min, new Vec3i(width, height, depth), name, manifest);
        }

        private void exportStrongholdAtPortal(ServerLevel level, BlockPos portal, List<String> manifest) throws IOException {
            HolderGetter<Structure> structures = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            Holder.Reference<Structure> stronghold = structures.getOrThrow(BuiltinStructures.STRONGHOLD);
            forceChunk(level, portal);
            if (!level.structureManager().getStructureWithPieceAt(portal, HolderSet.direct(stronghold)).isValid()) {
                throw new IOException("Configured 12-eye portal is not inside a generated stronghold piece at " + portal);
            }

            int width = 256;
            int height = 160;
            int depth = 256;
            int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE, portal.getX(), portal.getZ());
            int y = Math.max(level.getMinY(), Math.min(portal.getY() - 48, surfaceY - 32));
            BlockPos min = new BlockPos(portal.getX() - width / 2, y, portal.getZ() - depth / 2);
            System.out.println("Exporting verified 12-eye stronghold at portal " + portal);
            exportVolume(level, min, new Vec3i(width, height, depth), "vanilla_stronghold", manifest);
        }

        private List<RouteReplayMoment> loadRouteReplayMoments() throws IOException {
            List<RouteReplayMoment> moments = new ArrayList<>();
            if (this.options.replayJsonl == null || !Files.exists(this.options.replayJsonl)) {
                return moments;
            }
            for (String line : Files.readAllLines(this.options.replayJsonl)) {
                if (!line.contains("\"event\":\"golem_opened_stronghold_route\"")) {
                    continue;
                }
                int segment = jsonInt(line, "route_segments_opened", 0);
                if (segment < 1 || segment > 3) {
                    continue;
                }
                moments.add(new RouteReplayMoment(
                    segment,
                    jsonLong(line, "resource_id", 0L),
                    jsonDouble(line, "time_years", 0.0),
                    jsonDouble(line, "golem_created_year", jsonDouble(line, "time_years", 0.0)),
                    jsonBoolean(line, "pickup_has_coords", false),
                    new BlockPos(jsonInt(line, "pickup_x", 0), jsonInt(line, "pickup_y", 64), jsonInt(line, "pickup_z", 0)),
                    new BlockPos(jsonInt(line, "golem_x", 0), jsonInt(line, "golem_y", 64), jsonInt(line, "golem_z", 0)),
                    new BlockPos(jsonInt(line, "blast_x", 0), jsonInt(line, "blast_y", 32), jsonInt(line, "blast_z", 0)),
                    line.contains("\"ignition\":\"flame_arrow\"")
                ));
            }
            moments.sort((a, b) -> Integer.compare(a.segment, b.segment));
            return moments;
        }

        private void exportRouteReplayMoments(ServerLevel level, List<RouteReplayMoment> moments,
                                              List<String> manifest) throws IOException {
            Mutations cumulativeRoute = new Mutations("progressive stronghold route damage");
            for (RouteReplayMoment moment : moments) {
                String prefix = String.format("route_%02d", moment.segment);
                if (moment.pickupHasCoords) {
                    exportRoutePumpkinPickup(level, moment, prefix, manifest);
                } else {
                    System.out.println("Route " + moment.segment
                        + " pumpkin came from aggregate/loose provenance; exact outpost scene unavailable");
                }
                exportRouteGolemCreation(level, moment, prefix, manifest);
                exportRouteStrongholdBlast(level, moment, prefix, cumulativeRoute, manifest);
            }
        }

        private void exportRoutePumpkinPickup(ServerLevel level, RouteReplayMoment moment,
                                              String prefix, List<String> manifest) throws IOException {
            int width = 192;
            int depth = 192;
            int height = 160;
            BlockPos min = new BlockPos(moment.pickup.getX() - width / 2,
                                        Math.max(level.getMinY(), moment.pickup.getY() - 48),
                                        moment.pickup.getZ() - depth / 2);
            Vec3i size = new Vec3i(width, height, depth);
            forceChunks(level, min, size);
            BlockPos pumpkin = findBestResourceBlock(level, min, size, Blocks.CARVED_PUMPKIN);
            if (pumpkin == null) {
                throw new IOException("No carved pumpkin found at route " + moment.segment
                    + " outpost near " + moment.pickup);
            }
            Mutations pickup = new Mutations("route " + moment.segment + " pumpkin #" + moment.pumpkinId
                + " picked up from its generated pillager outpost");
            pickup.set(pumpkin, Blocks.AIR.defaultBlockState());
            pickup.addEntity(endermanAt(pumpkin.offset(1, -1, 0), "minecraft:carved_pumpkin"));
            writeReplaySchem(level, min, size, "route_outpost", prefix + "_pumpkin_pickup", pickup, manifest);
        }

        private void exportRouteGolemCreation(ServerLevel level, RouteReplayMoment moment,
                                              String prefix, List<String> manifest) throws IOException {
            int width = 96;
            int depth = 96;
            int height = 96;
            forceChunk(level, moment.golem);
            int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE,
                                           moment.golem.getX(), moment.golem.getZ());
            BlockPos min = new BlockPos(moment.golem.getX() - width / 2,
                                        Math.max(level.getMinY(), surfaceY - 24),
                                        moment.golem.getZ() - depth / 2);
            Vec3i size = new Vec3i(width, height, depth);
            forceChunks(level, min, size);
            BlockPos surface = findSnowfieldGolemSite(level, min, size);
            if (surface == null) {
                surface = new BlockPos(moment.golem.getX(), surfaceY, moment.golem.getZ());
            }
            Mutations golem = new Mutations("route " + moment.segment + " snow golem created from pumpkin #"
                + moment.pumpkinId + " at year " + moment.golemCreatedYear);
            buildSnowGolemCreationScene(level, min, size, golem, surface);
            writeReplaySchem(level, min, size, "route_snow_golem", prefix + "_snow_golem_created", golem, manifest);
        }

        private void exportRouteStrongholdBlast(ServerLevel level, RouteReplayMoment moment,
                                                String prefix, Mutations cumulative,
                                                List<String> manifest) throws IOException {
            BlockPos portal = this.options.strongholdPortal != null ? this.options.strongholdPortal : moment.blast;
            int width = 192;
            int depth = 192;
            int height = 160;
            forceChunk(level, portal);
            int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE, portal.getX(), portal.getZ());
            BlockPos min = new BlockPos(portal.getX() - width / 2,
                                        Math.max(level.getMinY(), Math.min(portal.getY() - 48, surfaceY - 32)),
                                        portal.getZ() - depth / 2);
            Vec3i size = new Vec3i(width, height, depth);
            forceChunks(level, min, size);
            BlockPos portalish = findBestResourceBlock(level, min, size, Blocks.END_PORTAL_FRAME);
            if (portalish == null) {
                throw new IOException("Could not find target portal frames for route segment " + moment.segment);
            }

            applyStrongholdPortalRouteStage(level, min, size, cumulative, portalish, moment.segment);
            Mutations snapshot = new Mutations("route segment " + moment.segment
                + " opened at year " + moment.years + "; includes all earlier route damage");
            snapshot.blocks.putAll(cumulative.blocks);
            BlockPos encounter = portalish.offset(moment.segment * 2 - 4, 7 + moment.segment * 2, 8 - moment.segment);
            snapshot.addEntity(simpleMob("minecraft:snow_golem", encounter.offset(-2, 0, 0), 0.0F, true));
            snapshot.addEntity(simpleMob(moment.flameArrow ? "minecraft:skeleton" : "minecraft:creeper",
                                         encounter.offset(2, 0, 0), 180.0F, true));
            writeReplaySchem(level, min, size, "route_stronghold", prefix + "_stronghold_route_blast",
                             snapshot, manifest);
        }

        private static final Pattern JSON_NUMBER_PATTERN =
            Pattern.compile("\"([A-Za-z0-9_]+)\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");

        private static String jsonNumber(String line, String key) {
            Matcher matcher = JSON_NUMBER_PATTERN.matcher(line);
            while (matcher.find()) {
                if (key.equals(matcher.group(1))) {
                    return matcher.group(2);
                }
            }
            return null;
        }

        private static int jsonInt(String line, String key, int fallback) {
            String value = jsonNumber(line, key);
            return value == null ? fallback : (int)Double.parseDouble(value);
        }

        private static long jsonLong(String line, String key, long fallback) {
            String value = jsonNumber(line, key);
            return value == null ? fallback : Long.parseLong(value);
        }

        private static double jsonDouble(String line, String key, double fallback) {
            String value = jsonNumber(line, key);
            return value == null ? fallback : Double.parseDouble(value);
        }

        private static boolean jsonBoolean(String line, String key, boolean fallback) {
            String token = "\"" + key + "\":";
            int at = line.indexOf(token);
            if (at < 0) return fallback;
            int value = at + token.length();
            return line.startsWith("true", value) || (!line.startsWith("false", value) && fallback);
        }

        private void exportSnowfield(ServerLevel level, List<String> manifest) throws IOException {
            Pair<BlockPos, Holder<Biome>> foundPair = level.findClosestBiome3d(
                biome -> biome.is(Biomes.SNOWY_PLAINS) || biome.is(Biomes.SNOWY_TAIGA) || biome.is(Biomes.SNOWY_SLOPES) || biome.is(Biomes.ICE_SPIKES),
                level.getSharedSpawnPos(),
                this.options.searchRadiusChunks * 16,
                32,
                64
            );
            if (foundPair == null) {
                throw new IOException("Could not locate a snowy biome within " + this.options.searchRadiusChunks + " chunks");
            }
            BlockPos found = foundPair.getFirst();
            level.getChunk(
                SectionPos.blockToSectionCoord(found.getX()),
                SectionPos.blockToSectionCoord(found.getZ()),
                ChunkStatus.FULL,
                true
            );
            int width = 192;
            int height = 112;
            int depth = 192;
            int y = Math.max(level.getMinY(), level.getHeight(Heightmap.Types.WORLD_SURFACE, found.getX(), found.getZ()) - 24);
            BlockPos min = new BlockPos(found.getX() - width / 2, y, found.getZ() - depth / 2);
            exportVolume(level, min, new Vec3i(width, height, depth), "vanilla_snowfield", manifest);
        }

        private void exportVolume(ServerLevel level, BlockPos min, Vec3i size, String name, List<String> manifest) throws IOException {
            forceChunks(level, min, size);
            StructureTemplate template = new StructureTemplate();
            template.fillFromWorld(level, min, size, true, Blocks.STRUCTURE_VOID);
            CompoundTag tag = template.save(new CompoundTag());
            Path nbtPath = this.options.outDir.resolve(name + ".nbt");
            Path schemPath = this.options.outDir.resolve(name + ".schem");
            NbtIo.writeCompressed(tag, nbtPath);
            if (level.dimension() == Level.END) {
                prepareBaseStateCache(level, min, size);
            }
            try {
                writeSpongeSchem(level, min, size, name, schemPath, Mutations.none());
                manifest.add("  {\"name\":\"" + name + "\",\"dimension\":\"" + level.dimension().location()
                    + "\",\"nbt\":\"" + nbtPath.toAbsolutePath().toString().replace("\\", "\\\\")
                    + "\",\"schem\":\"" + schemPath.toAbsolutePath().toString().replace("\\", "\\\\")
                    + "\",\"min\":[" + min.getX() + "," + min.getY() + "," + min.getZ() + "]"
                    + ",\"size\":[" + size.getX() + "," + size.getY() + "," + size.getZ() + "]}");
                exportReplayMutations(level, min, size, name, manifest);
            } finally {
                clearBaseStateCache();
            }
        }

        private void prepareBaseStateCache(ServerLevel level, BlockPos min, Vec3i size) {
            int volume = size.getX() * size.getY() * size.getZ();
            BlockState[] states = new BlockState[volume];
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            int index = 0;
            for (int y = 0; y < size.getY(); y++) {
                for (int z = 0; z < size.getZ(); z++) {
                    for (int x = 0; x < size.getX(); x++) {
                        pos.set(min.getX() + x, min.getY() + y, min.getZ() + z);
                        states[index++] = level.getBlockState(pos);
                    }
                }
            }
            this.baseStateCache = states;
            this.baseStateCacheLevel = level;
            this.baseStateCacheMin = min.immutable();
            this.baseStateCacheSize = size;
        }

        private void clearBaseStateCache() {
            this.baseStateCache = null;
            this.baseStateCacheLevel = null;
            this.baseStateCacheMin = null;
            this.baseStateCacheSize = null;
        }

        private BlockState baseStateAt(ServerLevel level, BlockPos min, Vec3i size, int x, int y, int z, BlockPos pos) {
            if (this.baseStateCache != null
                && this.baseStateCacheLevel == level
                && min.equals(this.baseStateCacheMin)
                && size.equals(this.baseStateCacheSize)) {
                return this.baseStateCache[y * size.getX() * size.getZ() + z * size.getX() + x];
            }
            return level.getBlockState(pos);
        }

        private void writeReplaySchem(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            String cleanContext,
            String name,
            Mutations mutations,
            List<String> manifest
        ) throws IOException {
            Path schemPath = this.options.outDir.resolve(name + ".schem");
            writeSpongeSchem(level, min, size, name, schemPath, mutations);
            if (this.options.writeWorld) {
                this.pendingWorldReplays.add(new PendingWorldReplay(level, name, mutations));
            }
            manifest.add("  {\"name\":\"" + name + "\",\"kind\":\"replay_mutation\",\"context\":\"" + cleanContext
                + "\",\"dimension\":\"" + level.dimension().location()
                + "\",\"schem\":\"" + schemPath.toAbsolutePath().toString().replace("\\", "\\\\")
                + "\",\"min\":[" + min.getX() + "," + min.getY() + "," + min.getZ() + "]"
                + ",\"size\":[" + size.getX() + "," + size.getY() + "," + size.getZ() + "]"
                + ",\"world_written\":" + this.options.writeWorld
                + ",\"world_blocks_queued\":" + mutations.blocks.size()
                + ",\"world_entities_queued\":" + mutations.entities.size()
                + ",\"route_blast_centers\":" + jsonBlockPositions(mutations.routeBlastCenters)
                + ",\"route_useful_blast_centers\":" + jsonBlockPositions(mutations.routeUsefulBlastCenters)
                + ",\"route_underground_miss_centers\":" + jsonBlockPositions(mutations.routeUndergroundMissCenters)
                + ",\"route_surface_miss_centers\":" + jsonBlockPositions(mutations.routeSurfaceMissCenters)
                + ",\"summary\":\"" + mutations.summary.replace("\\", "\\\\").replace("\"", "\\\"") + "\"}");
        }

        private List<String> applyPendingWorldReplays() {
            List<String> rows = new ArrayList<>();
            for (PendingWorldReplay pending : this.pendingWorldReplays) {
                WorldWriteCounts counts = applyReplayMutationsToWorld(pending.level, pending.name, pending.mutations);
                rows.add("  {\"name\":\"" + pending.name
                    + "\",\"dimension\":\"" + pending.level.dimension().location()
                    + "\",\"blocks_written\":" + counts.blocks
                    + ",\"entities_written\":" + counts.entities + "}");
            }
            return rows;
        }

        private void writeWorldWriterManifest(List<String> rows) throws IOException {
            Files.writeString(
                this.options.outDir.resolve("world_writer_manifest.json"),
                "[\n" + String.join(",\n", rows) + "\n]\n"
            );
        }

        private WorldWriteCounts applyReplayMutationsToWorld(ServerLevel level, String replayName, Mutations mutations) {
            int blocksWritten = 0;
            for (Map.Entry<BlockPos, BlockState> entry : mutations.blocks.entrySet()) {
                BlockPos pos = entry.getKey();
                forceChunk(level, pos);
                if (level.setBlock(pos, entry.getValue(), 3)) {
                    blocksWritten++;
                }
            }

            int entitiesWritten = 0;
            for (SyntheticEntity synthetic : mutations.entities) {
                CompoundTag tag = synthetic.toWorldEntityTag();
                tag.putString("MCMacroReplay", replayName);
                Entity loaded = EntityType.loadEntityRecursive(tag, level, EntitySpawnReason.LOAD, entity -> {
                    entity.moveTo(synthetic.x, synthetic.y, synthetic.z, synthetic.yaw, synthetic.pitch);
                    return entity;
                });
                if (loaded != null) {
                    forceChunk(level, loaded.blockPosition());
                    if (level.addFreshEntity(loaded)) {
                        entitiesWritten++;
                    }
                }
            }
            return new WorldWriteCounts(blocksWritten, entitiesWritten);
        }

        private void writeSpongeSchem(ServerLevel level, BlockPos min, Vec3i size, String name, Path path, Mutations mutations) throws IOException {
            Map<String, Integer> palette = new LinkedHashMap<>();
            ByteArrayOutputStream blockData = new ByteArrayOutputStream(size.getX() * size.getY() * size.getZ());
            ListTag blockEntities = new ListTag();
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            BlockPos endPodiumOrigin = level.dimension() == Level.END ? findEndPodiumOrigin(level, min, size) : null;

            for (int y = 0; y < size.getY(); y++) {
                for (int z = 0; z < size.getZ(); z++) {
                    for (int x = 0; x < size.getX(); x++) {
                        pos.set(min.getX() + x, min.getY() + y, min.getZ() + z);
                        BlockPos global = pos.immutable();
                        BlockState state = mutations.blocks.get(global);
                        if (state == null) {
                            state = baseStateAt(level, min, size, x, y, z, pos);
                        }
                        BlockState podiumState = endPodiumOrigin == null ? null : inactiveEndPodiumState(endPodiumOrigin, global);
                        if (podiumState != null) {
                            state = podiumState;
                        }
                        BlockState endSpawnState = level.dimension() == Level.END ? endSpawnPlatformState(global) : null;
                        if (endSpawnState != null) {
                            state = endSpawnState;
                        }
                        String stateName = spongeBlockStateName(state);
                        int paletteIndex = palette.computeIfAbsent(stateName, ignored -> palette.size());
                        writeVarInt(blockData, paletteIndex);

                        BlockEntity blockEntity = mutations.blocks.containsKey(global) || !state.hasBlockEntity()
                            ? null
                            : level.getBlockEntity(pos);
                        if (blockEntity != null) {
                            CompoundTag data = blockEntity.saveWithFullMetadata(this.registryAccess());
                            CompoundTag schemBlockEntity = new CompoundTag();
                            schemBlockEntity.putString("Id", data.getString("id"));
                            schemBlockEntity.put("Pos", new IntArrayTag(new int[]{x, y, z}));
                            data.remove("x");
                            data.remove("y");
                            data.remove("z");
                            data.remove("id");
                            schemBlockEntity.put("Data", data);
                            blockEntities.add(schemBlockEntity);
                        }
                    }
                }
            }

            CompoundTag root = new CompoundTag();
            CompoundTag schematic = new CompoundTag();
            root.put("Schematic", schematic);
            schematic.putInt("Version", 3);
            // Match the existing C schematic exporters and keep WorldEdit 7.3.x on
            // older 1.21 instances from treating the schematic as newer/incompatible.
            schematic.putInt("DataVersion", 3955);
            schematic.putShort("Width", (short)size.getX());
            schematic.putShort("Height", (short)size.getY());
            schematic.putShort("Length", (short)size.getZ());
            int[] pasteOffset = schematicPasteOffset(level, min, size, mutations);
            schematic.put("Offset", new IntArrayTag(pasteOffset));

            CompoundTag metadata = new CompoundTag();
            metadata.putString("Name", name);
            metadata.putString("Author", "MCMacro MCP Reborn vanilla exporter");
            metadata.putLong("Date", 0L);
            metadata.putString("WorldSeed", Long.toString(this.options.seed));
            metadata.putString("SourceDimension", level.dimension().location().toString());
            metadata.putIntArray("SourceMin", new int[]{min.getX(), min.getY(), min.getZ()});
            metadata.putIntArray("PasteOffset", pasteOffset);
            metadata.putString("ReplaySummary", mutations.summary);
            schematic.put("Metadata", metadata);

            CompoundTag blocks = new CompoundTag();
            CompoundTag paletteTag = new CompoundTag();
            for (Map.Entry<String, Integer> entry : palette.entrySet()) {
                paletteTag.putInt(entry.getKey(), entry.getValue());
            }
            blocks.put("Palette", paletteTag);
            blocks.putInt("PaletteMax", palette.size());
            blocks.putByteArray("Data", blockData.toByteArray());
            blocks.put("BlockEntities", blockEntities);
            schematic.put("Blocks", blocks);

            CompoundTag biomes = new CompoundTag();
            CompoundTag biomePalette = new CompoundTag();
            biomePalette.putInt(level.dimension() == Level.END ? "minecraft:the_end" : "minecraft:plains", 0);
            biomes.put("Palette", biomePalette);
            biomes.putInt("PaletteMax", 1);
            ByteArrayOutputStream biomeData = new ByteArrayOutputStream(size.getX() * size.getY() * size.getZ());
            int volume = size.getX() * size.getY() * size.getZ();
            for (int i = 0; i < volume; i++) {
                writeVarInt(biomeData, 0);
            }
            biomes.putByteArray("Data", biomeData.toByteArray());
            schematic.put("Biomes", biomes);

            ListTag entities = new ListTag();
            for (SyntheticEntity entity : mutations.entities) {
                entities.add(entity.toTag(min));
            }
            schematic.put("Entities", entities);
            NbtIo.writeCompressed(root, path);
        }

        @Nullable
        private static BlockState endSpawnPlatformState(BlockPos pos) {
            int dx = pos.getX() - END_SPAWN_PLATFORM_ORIGIN.getX();
            int dy = pos.getY() - END_SPAWN_PLATFORM_ORIGIN.getY();
            int dz = pos.getZ() - END_SPAWN_PLATFORM_ORIGIN.getZ();
            if (Math.abs(dx) > 2 || Math.abs(dz) > 2 || dy < -1 || dy >= 3) {
                return null;
            }
            return dy == -1 ? Blocks.OBSIDIAN.defaultBlockState() : Blocks.AIR.defaultBlockState();
        }

        private int[] schematicPasteOffset(ServerLevel level, BlockPos min, Vec3i size, Mutations mutations) {
            if (level.dimension() != Level.END) {
                return new int[]{0, 0, 0};
            }

            int centerX = min.getX() + size.getX() / 2;
            int centerZ = min.getZ() + size.getZ() / 2;
            BlockPos surface = topEndIslandGroundOrPlaced(
                level,
                min,
                size,
                mutations,
                centerX,
                centerZ,
                min.getY(),
                min.getY() + size.getY() - 1
            );
            int surfaceLocalY = surface == null ? size.getY() / 3 : surface.getY() - min.getY();

            return new int[]{-size.getX() / 2, -surfaceLocalY, -size.getZ() / 2};
        }

        private static BlockPos findEndPodiumOrigin(ServerLevel level, BlockPos min, Vec3i size) {
            if (0 < min.getX() || 0 >= min.getX() + size.getX() || 0 < min.getZ() || 0 >= min.getZ() + size.getZ()) {
                return null;
            }
            BlockPos support = topEndIslandGroundOnly(level, min, size, 0, 0, min.getY(), min.getY() + size.getY() - 2);
            return support == null ? new BlockPos(0, 64, 0) : support.above();
        }

        @Nullable
        private static BlockState inactiveEndPodiumState(BlockPos origin, BlockPos pos) {
            int dx = pos.getX() - origin.getX();
            int dy = pos.getY() - origin.getY();
            int dz = pos.getZ() - origin.getZ();

            if (dx == 0 && dz == 0 && dy >= 0 && dy < 4) {
                return Blocks.BEDROCK.defaultBlockState();
            }
            if (dy == 2) {
                for (Direction direction : Direction.Plane.HORIZONTAL) {
                    if (pos.equals(origin.above(2).relative(direction))) {
                        return Blocks.WALL_TORCH.defaultBlockState().setValue(WallTorchBlock.FACING, direction);
                    }
                }
            }
            if (dx < -4 || dx > 4 || dz < -4 || dz > 4 || dy < -1 || dy > 32) {
                return null;
            }

            double distSqr = dx * dx + dy * dy + dz * dz;
            boolean inner = distSqr < 2.5 * 2.5;
            boolean outer = distSqr < 3.5 * 3.5;
            if (!inner && !outer) {
                return null;
            }
            if (pos.getY() < origin.getY()) {
                return inner ? Blocks.BEDROCK.defaultBlockState() : Blocks.END_STONE.defaultBlockState();
            }
            if (pos.getY() > origin.getY()) {
                return Blocks.AIR.defaultBlockState();
            }
            return inner ? Blocks.AIR.defaultBlockState() : Blocks.BEDROCK.defaultBlockState();
        }

        private static void writeVarInt(ByteArrayOutputStream out, int value) {
            int remaining = value;
            while ((remaining & -128) != 0) {
                out.write(remaining & 127 | 128);
                remaining >>>= 7;
            }
            out.write(remaining);
        }

        private static String spongeBlockStateName(BlockState state) {
            CompoundTag tag = NbtUtils.writeBlockState(state);
            String name = tag.getString("Name");
            if (!tag.contains("Properties", 10)) {
                return name;
            }

            CompoundTag properties = tag.getCompound("Properties");
            if (properties.isEmpty()) {
                return name;
            }

            StringBuilder builder = new StringBuilder(name);
            builder.append('[');
            boolean first = true;
            for (String key : new TreeSet<>(properties.getAllKeys())) {
                if (!first) {
                    builder.append(',');
                }
                first = false;
                builder.append(key).append('=').append(properties.getString(key));
            }
            builder.append(']');
            return builder.toString();
        }

        private void exportReplayMutations(ServerLevel level, BlockPos min, Vec3i size, String cleanContext, List<String> manifest) throws IOException {
            if (cleanContext.equals("vanilla_outpost")) {
                BlockPos pumpkin = findBestResourceBlock(level, min, size, Blocks.CARVED_PUMPKIN);
                if (pumpkin != null) {
                    Mutations pickup = new Mutations("first carved pumpkin pickup: actual carved pumpkin removed from generated outpost, Enderman shown carrying it; early local Enderman terrain churn is light and biome-limited");
                    applyTimeScaledEndermanTerrainChurn(level, min, size, pickup, new Rng(this.options.seed ^ 0x0A710001L), 10000.0, cleanContext);
                    pickup.set(pumpkin, Blocks.AIR.defaultBlockState());
                    pickup.addEntity(endermanAt(pumpkin.offset(1, -1, 0), "minecraft:carved_pumpkin"));
                    exportLocalReplay(level, min, size, cleanContext, "replay_01_first_carved_pumpkin_picked_up", pickup, manifest);
                }
            } else if (cleanContext.equals("vanilla_mansion")) {
                BlockPos tnt = findBestResourceBlock(level, min, size, Blocks.TNT);
                if (tnt != null) {
                    Mutations pickup = new Mutations("first mansion TNT pickup: actual TNT removed from generated mansion room, Enderman shown carrying TNT; dark-forest terrain churn outside the mansion remains low because most mansion material is not Enderman-carryable");
                    applyTimeScaledEndermanTerrainChurn(level, min, size, pickup, new Rng(this.options.seed ^ 0x0A710002L), 100000.0, cleanContext);
                    pickup.set(tnt, Blocks.AIR.defaultBlockState());
                    pickup.addEntity(endermanAt(tnt.offset(1, 0, 0), "minecraft:tnt"));
                    exportLocalReplay(level, min, size, cleanContext, "replay_02_first_tnt_picked_up", pickup, manifest);
                }
            } else if (cleanContext.equals("vanilla_snowfield")) {
                BlockPos surface = findSnowfieldGolemSite(level, min, size);
                if (surface != null) {
                    Mutations golem = new Mutations("first snow golem created: Enderman pumpkin placement completed a two-snow-block stack; snow blocks and pumpkin are consumed, with moderate nearby Enderman terrain churn accumulated by this later milestone");
                    applyTimeScaledEndermanTerrainChurn(level, min, size, golem, new Rng(this.options.seed ^ 0x0A710003L), 1000000.0, cleanContext);
                    buildSnowGolemCreationScene(level, min, size, golem, surface);
                    exportLocalReplay(level, min, size, cleanContext, "replay_03_first_snow_golem_created", golem, manifest);
                }
            } else if (cleanContext.equals("vanilla_stronghold")) {
                BlockPos portalish = findBestResourceBlock(level, min, size, Blocks.END_PORTAL_FRAME);
                if (portalish == null) {
                    portalish = findNonAirCenter(level, min, size);
                }
                if (portalish != null) {
                    Mutations creeper = new Mutations("stronghold route creeper blast: snow golem lured a creeper; blast removes terrain and almost certainly kills the golem");
                    applyExplosion(level, min, size, creeper, portalish.offset(0, 7, 8), 5.0, false);
                    creeper.addEntity(simpleMob("minecraft:snow_golem", portalish.offset(-2, 7, 7), 0.0F, true));
                    creeper.addEntity(simpleMob("minecraft:creeper", portalish.offset(2, 7, 7), 180.0F, true));
                    exportLocalReplay(level, min, size, cleanContext, "replay_04_stronghold_creeper_route_blast", creeper, manifest, false);

                    Mutations tnt = new Mutations("stronghold TNT chain blast: loose TNT triggered by snow-golem/skeleton encounter; rough multi-blast damage opens route space");
                    BlockPos tntPos = portalish.offset(3, 6, -5);
                    tnt.set(tntPos, Blocks.TNT.defaultBlockState());
                    applyExplosion(level, min, size, tnt, tntPos, 6.5, true);
                    tnt.addEntity(simpleMob("minecraft:snow_golem", tntPos.offset(-3, 0, 2), 0.0F, true));
                    tnt.addEntity(simpleMob("minecraft:skeleton", tntPos.offset(5, 0, -1), 180.0F, false));
                    exportLocalReplay(level, min, size, cleanContext, "replay_05_stronghold_tnt_route_blast", tnt, manifest, false);

                    Mutations completed = new Mutations("completed stronghold route: repeated creeper and TNT blasts have opened a rough traversable path from the upper terrain into the naturally completed End portal room");
                    applyCompletedStrongholdPortalRoute(level, min, size, completed, portalish);
                    exportLocalReplay(level, min, size, cleanContext, "replay_05b_stronghold_completed_blasted_path", completed, manifest);
                }
            } else if (cleanContext.equals("vanilla_end_island")) {
                List<BlockPos> crystalPositions = findGeneratedCrystalPositions(level, min, size);
                if (crystalPositions.size() != 10) {
                    throw new IllegalStateException("Expected 10 generated End crystal pedestals, found " + crystalPositions.size());
                }
                BlockPos crystalPos = findShortestCrystalPosition(crystalPositions);
                BlockPos pillarTop = crystalPos.below(2);

                boolean crystalIntermediateOnly = this.options.only.contains("end-crystal-intermediate")
                    && !this.options.only.contains("end");
                if (!crystalIntermediateOnly) {
                    exportIntermediateEndClutter(
                        level, min, size, "end_island_clutter_light", 4, 4500, 8,
                        "light intermediate Enderman clutter: mostly one- and two-block deposits with a maximum accumulated depth of four blocks",
                        0x1A17C11L, manifest
                    );
                    exportIntermediateEndClutter(
                        level, min, size, "end_island_clutter_medium", 7, 8500, 14,
                        "medium intermediate Enderman clutter: broader grounded deposits with a maximum accumulated depth of seven blocks",
                        0x1A17C12L, manifest
                    );
                    exportIntermediateEndClutter(
                        level, min, size, "end_island_clutter_heavy", 10, 13500, 20,
                        "heavy intermediate Enderman clutter: dense but pre-route accumulation with a maximum accumulated depth of ten blocks",
                        0x1A17C13L, manifest
                    );
                }
                if (this.options.only.contains("end-clutter") && !this.options.only.contains("end")) {
                    return;
                }

                Mutations firstBroken = new Mutations("first End crystal broken: a smaller early Enderman accumulation reaches the shortest pillar; its crystal has exploded while the other nine remain");
                buildMessyEndermanRoute(level, min, size, firstBroken, pillarTop, crystalPos, false);
                softenEndermanPlacementProfile(
                    level,
                    min,
                    size,
                    firstBroken,
                    new Rng(this.options.seed ^ 0x50F706L),
                    List.of(),
                    12000
                );
                ensurePostBlastCrystalReachability(
                    level,
                    min,
                    size,
                    firstBroken,
                    List.of(crystalPos),
                    new Rng(this.options.seed ^ 0xF1A706L)
                );
                scatterPillarPlacements(
                    level,
                    min,
                    size,
                    firstBroken,
                    crystalPositions,
                    new Rng(this.options.seed ^ 0xB10C706L),
                    18
                );
                applyCrystalExplosion(level, min, size, firstBroken, crystalPos);
                applyRecentPerchBreakage(
                    level,
                    min,
                    size,
                    firstBroken,
                    new Rng(this.options.seed ^ 0xD2A606L),
                    6
                );
                addRemainingEndCrystals(firstBroken, crystalPositions, crystalPos);
                firstBroken.addEntity(simpleMob("minecraft:snow_golem", crystalPos.offset(-5, -2, 3), 45.0F, false));
                firstBroken.addEntity(simpleMob("minecraft:skeleton", crystalPos.offset(6, -2, -2), 225.0F, false));
                if (!crystalIntermediateOnly) {
                    exportLocalReplay(level, min, size, cleanContext, "replay_06_first_end_crystal_broken", firstBroken, manifest);
                }

                exportIntermediateCrystalDestructionStage(
                    level, min, size, crystalPositions, crystalPos, 4,
                    "replay_06b_four_end_crystals_broken", 2200, 110, 18, 9,
                    "four End crystals broken: routes and grounded Enderman debris have expanded beyond the first pillar while six crystals remain active",
                    0xC4A604L, manifest
                );
                exportIntermediateCrystalDestructionStage(
                    level, min, size, crystalPositions, crystalPos, 7,
                    "replay_06c_seven_end_crystals_broken", 4200, 210, 35, 11,
                    "seven End crystals broken: late-stage debris reaches most pillars while three crystals remain active",
                    0xC7A607L, manifest
                );
                if (crystalIntermediateOnly) {
                    return;
                }

                Mutations allBroken = new Mutations("all End crystals broken: later Enderman deposits deepen the same accumulation field and all ten crystal explosions have damaged their pillar tops and cages");
                buildMessyEndermanRoute(level, min, size, allBroken, pillarTop, crystalPos, true);
                buildAllCrystalApproaches(level, min, size, allBroken, crystalPositions, crystalPos);
                softenEndermanPlacementProfile(
                    level,
                    min,
                    size,
                    allBroken,
                    new Rng(this.options.seed ^ 0x50F707L),
                    List.of(),
                    18000
                );
                ensurePostBlastCrystalReachability(
                    level,
                    min,
                    size,
                    allBroken,
                    crystalPositions,
                    new Rng(this.options.seed ^ 0xF1A707L)
                );
                scatterPillarPlacements(
                    level,
                    min,
                    size,
                    allBroken,
                    crystalPositions,
                    new Rng(this.options.seed ^ 0xB10C707L),
                    18
                );
                applyAllCrystalExplosions(level, min, size, allBroken, crystalPositions);
                scatterPillarPlacements(
                    level,
                    min,
                    size,
                    allBroken,
                    crystalPositions,
                    new Rng(this.options.seed ^ 0xA57C707L),
                    10
                );
                applyRecentPerchBreakage(
                    level,
                    min,
                    size,
                    allBroken,
                    new Rng(this.options.seed ^ 0xD2A607L),
                    14
                );
                exportLocalReplay(level, min, size, cleanContext, "replay_07_all_end_crystals_broken", allBroken, manifest);

                Mutations dragon = new Mutations("dragon TNT hit attempt after all crystals were destroyed: the accumulated Enderman rubble remains and TNT is scattered near center");
                buildEndDragonTntScene(level, min, size, dragon, pillarTop, crystalPos, crystalPositions, true);
                exportLocalReplay(level, min, size, cleanContext, "replay_08_end_tnt_dragon_damage", dragon, manifest);

                Mutations killed = new Mutations("dragon killed: all crystal blast damage and accumulated Enderman rubble remain while a zero-health dragon begins the vanilla death animation above the exit fountain");
                buildEndDragonTntScene(level, min, size, killed, pillarTop, crystalPos, crystalPositions, false);
                BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
                BlockPos deathPosition = (podiumOrigin == null ? new BlockPos(0, 64, 0) : podiumOrigin).above(8);
                killed.addEntity(dyingDragonAt(deathPosition, 180.0F));
                exportLocalReplay(level, min, size, cleanContext, "replay_09_dragon_killed_over_fountain", killed, manifest);
            }
        }

        private void exportIntermediateEndClutter(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            String name,
            int maxDepth,
            int targetBlocks,
            int endermen,
            String summary,
            long salt,
            List<String> manifest
        ) throws IOException {
            Mutations clutter = new Mutations(summary);
            Rng rng = new Rng(this.options.seed ^ salt);
            buildBoundedIntermediateEndClutter(level, min, size, clutter, rng, maxDepth, targetBlocks);
            addEndermenOnIsland(level, min, size, clutter, new Rng(this.options.seed ^ salt ^ 0xE0D3L), endermen);
            exportLocalReplay(level, min, size, "vanilla_end_island", name, clutter, manifest);
        }

        private void exportIntermediateCrystalDestructionStage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            List<BlockPos> crystalPositions,
            BlockPos firstCrystal,
            int destroyedCount,
            String name,
            int extraScatter,
            int extraMounds,
            int extraDrifts,
            int recentPerches,
            String summary,
            long salt,
            List<String> manifest
        ) throws IOException {
            List<BlockPos> ordered = new ArrayList<>(crystalPositions);
            ordered.sort(Comparator.comparingInt((BlockPos p) -> p.getY())
                .thenComparingInt(p -> p.getX())
                .thenComparingInt(p -> p.getZ()));
            ordered.remove(firstCrystal);
            ordered.add(0, firstCrystal);
            List<BlockPos> destroyed = new ArrayList<>(ordered.subList(0, Math.min(destroyedCount, ordered.size())));

            Mutations stage = new Mutations(summary);
            BlockPos pillarTop = firstCrystal.below(2);
            buildMessyEndermanRoute(level, min, size, stage, pillarTop, firstCrystal, false);
            buildAllCrystalApproaches(level, min, size, stage, destroyed, firstCrystal);
            scatterEndermanPlacements(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0x61L),
                pillarTop, extraScatter, 3
            );
            buildEndermanRubbleMounds(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0x72L), extraMounds
            );
            buildEndermanDeepDrifts(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0x83L), extraDrifts
            );
            softenEndermanPlacementProfile(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0x94L),
                List.of(), destroyedCount <= 4 ? 14000 : 16000
            );
            ensurePostBlastCrystalReachability(
                level, min, size, stage, destroyed, new Rng(this.options.seed ^ salt ^ 0xA5L)
            );
            scatterPillarPlacements(
                level, min, size, stage, crystalPositions,
                new Rng(this.options.seed ^ salt ^ 0xB6L), 18
            );
            for (BlockPos crystal : destroyed) {
                applyCrystalExplosion(level, min, size, stage, crystal);
            }
            scatterPillarPlacements(
                level, min, size, stage, destroyed,
                new Rng(this.options.seed ^ salt ^ 0xC7L), 7
            );
            applyRecentPerchBreakage(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0xD8L), recentPerches
            );
            addRemainingEndCrystals(stage, crystalPositions, destroyed);
            addEndermenOnIsland(
                level, min, size, stage, new Rng(this.options.seed ^ salt ^ 0xE9L),
                destroyedCount <= 4 ? 20 : 22
            );
            exportLocalReplay(level, min, size, "vanilla_end_island", name, stage, manifest);
        }

        private void buildBoundedIntermediateEndClutter(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int maxDepth,
            int targetBlocks
        ) {
            List<BlockPos> ground = collectEndIslandGround(level, min, size);
            if (ground.isEmpty()) {
                return;
            }
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            Map<Long, Integer> columnDepths = new HashMap<>();
            int placed = 0;

            // Give each stage one broad, rough high point so the requested cap is
            // represented by accumulated terrain rather than an isolated pillar.
            BlockPos peak = null;
            for (int attempt = 0; attempt < 200 && peak == null; attempt++) {
                BlockPos candidate = ground.get(rng.nextInt(ground.size()));
                if (candidate.getY() >= END_EXPOSED_SURFACE_MIN_Y
                    && Math.abs(candidate.getX()) > 24 && Math.abs(candidate.getZ()) > 24) {
                    peak = candidate;
                }
            }
            if (peak != null) {
                int radius = Math.max(4, maxDepth / 2 + 2);
                for (int dz = -radius; dz <= radius; dz++) {
                    for (int dx = -radius; dx <= radius; dx++) {
                        double distance = Math.sqrt(dx * dx + dz * dz);
                        if (distance > radius + rng.nextDouble() * 0.8 - 0.4) {
                            continue;
                        }
                        BlockPos support = topEndIslandGroundOnly(
                            level, min, size, peak.getX() + dx, peak.getZ() + dz,
                            END_MAIN_SURFACE_MIN_Y, END_MAIN_SURFACE_MAX_Y
                        );
                        if (support == null) {
                            continue;
                        }
                        int depth = Math.max(1, Math.min(maxDepth,
                            maxDepth - (int)Math.floor(distance * 1.35) + rng.nextInt(3) - 1));
                        if (dx == 0 && dz == 0) {
                            depth = maxDepth;
                        }
                        placed += placeBoundedClutterColumn(
                            level, min, size, mutations, podiumOrigin, rng,
                            support, depth, maxDepth, columnDepths
                        );
                    }
                }
            }

            int attempts = targetBlocks * 18;
            for (int attempt = 0; attempt < attempts && placed < targetBlocks; attempt++) {
                BlockPos support = ground.get(rng.nextInt(ground.size()));
                if (support.getY() < END_EXPOSED_SURFACE_MIN_Y) {
                    continue;
                }
                int desiredDepth = 1;
                int continuationPercent = maxDepth <= 4 ? 24 : maxDepth <= 7 ? 34 : 42;
                while (desiredDepth < maxDepth && rng.nextInt(100) < continuationPercent) {
                    desiredDepth++;
                    continuationPercent = Math.max(8, continuationPercent - 7);
                }
                placed += placeBoundedClutterColumn(
                    level, min, size, mutations, podiumOrigin, rng,
                    support, desiredDepth, maxDepth, columnDepths
                );
            }

            applyEndSpawnPlatformEgress(
                level, min, size, mutations,
                new Rng(this.options.seed ^ maxDepth ^ 0xE65E551L), 1
            );
        }

        private int placeBoundedClutterColumn(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            @Nullable BlockPos podiumOrigin,
            Rng rng,
            BlockPos support,
            int desiredDepth,
            int maxDepth,
            Map<Long, Integer> columnDepths
        ) {
            long key = BlockPos.asLong(support.getX(), 0, support.getZ());
            int existingDepth = columnDepths.getOrDefault(key, 0);
            int targetDepth = Math.min(maxDepth, Math.max(existingDepth, desiredDepth));
            int added = 0;
            for (int depth = existingDepth + 1; depth <= targetDepth; depth++) {
                BlockPos target = support.above(depth);
                if (!canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                    break;
                }
                mutations.set(target, weightedEndermanCarryBlock(rng));
                existingDepth = depth;
                added++;
            }
            columnDepths.put(key, existingDepth);
            return added;
        }

        private void exportLocalReplay(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            String cleanContext,
            String name,
            Mutations mutations,
            List<String> manifest
        ) throws IOException {
            writeReplaySchem(level, min, size, cleanContext, name, mutations, manifest);
        }

        private void exportLocalReplay(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            String cleanContext,
            String name,
            Mutations mutations,
            List<String> manifest,
            boolean writeToWorld
        ) throws IOException {
            Path schemPath = this.options.outDir.resolve(name + ".schem");
            writeSpongeSchem(level, min, size, name, schemPath, mutations);
            if (writeToWorld && this.options.writeWorld) {
                this.pendingWorldReplays.add(new PendingWorldReplay(level, name, mutations));
            }
            manifest.add("  {\"name\":\"" + name + "\",\"kind\":\"replay_mutation\",\"context\":\"" + cleanContext
                + "\",\"dimension\":\"" + level.dimension().location()
                + "\",\"schem\":\"" + schemPath.toAbsolutePath().toString().replace("\\", "\\\\")
                + "\",\"min\":[" + min.getX() + "," + min.getY() + "," + min.getZ() + "]"
                + ",\"size\":[" + size.getX() + "," + size.getY() + "," + size.getZ() + "]"
                + ",\"world_written\":" + (writeToWorld && this.options.writeWorld)
                + ",\"world_blocks_queued\":" + mutations.blocks.size()
                + ",\"world_entities_queued\":" + mutations.entities.size()
                + ",\"route_blast_centers\":" + jsonBlockPositions(mutations.routeBlastCenters)
                + ",\"route_useful_blast_centers\":" + jsonBlockPositions(mutations.routeUsefulBlastCenters)
                + ",\"route_underground_miss_centers\":" + jsonBlockPositions(mutations.routeUndergroundMissCenters)
                + ",\"route_surface_miss_centers\":" + jsonBlockPositions(mutations.routeSurfaceMissCenters)
                + ",\"summary\":\"" + mutations.summary.replace("\\", "\\\\").replace("\"", "\\\"") + "\"}");
        }

        private static String jsonBlockPositions(List<BlockPos> positions) {
            StringBuilder out = new StringBuilder("[");
            for (int i = 0; i < positions.size(); i++) {
                if (i > 0) {
                    out.append(',');
                }
                BlockPos p = positions.get(i);
                out.append('[').append(p.getX()).append(',').append(p.getY()).append(',').append(p.getZ()).append(']');
            }
            return out.append(']').toString();
        }

        private BlockPos findBestResourceBlock(ServerLevel level, BlockPos min, Vec3i size, Block block) {
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            BlockPos best = null;
            int bestScore = Integer.MIN_VALUE;
            int cx = min.getX() + size.getX() / 2;
            int cz = min.getZ() + size.getZ() / 2;
            for (int y = 0; y < size.getY(); y++) {
                for (int z = 0; z < size.getZ(); z++) {
                    for (int x = 0; x < size.getX(); x++) {
                        pos.set(min.getX() + x, min.getY() + y, min.getZ() + z);
                        if (!level.getBlockState(pos).is(block)) {
                            continue;
                        }
                        int score = y * 4 - Math.abs(pos.getX() - cx) - Math.abs(pos.getZ() - cz);
                        if (hasNeighbor(level, pos, Blocks.HAY_BLOCK)) {
                            score += 2000;
                        }
                        if (hasNeighbor(level, pos, Blocks.TNT)) {
                            score += 1000;
                        }
                        if (score > bestScore) {
                            bestScore = score;
                            best = pos.immutable();
                        }
                    }
                }
            }
            if (best != null) {
                return best;
            }

            int fallbackX = min.getX() + size.getX() / 2;
            int fallbackZ = min.getZ() + size.getZ() / 2;
            int fallbackY = level.getHeight(Heightmap.Types.WORLD_SURFACE, fallbackX, fallbackZ);
            BlockPos fallback = new BlockPos(fallbackX, fallbackY, fallbackZ);
            return inside(min, size, fallback) ? fallback : null;
        }

        private BlockPos findSnowfieldGolemSite(ServerLevel level, BlockPos min, Vec3i size) {
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            int cx = min.getX() + size.getX() / 2;
            int cz = min.getZ() + size.getZ() / 2;
            BlockPos best = null;
            int bestScore = Integer.MIN_VALUE;
            for (int z = 8; z < size.getZ() - 8; z++) {
                for (int x = 8; x < size.getX() - 8; x++) {
                    int wx = min.getX() + x;
                    int wz = min.getZ() + z;
                    int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, wx, wz);
                    pos.set(wx, y, wz);
                    if (!inside(min, size, pos)) {
                        continue;
                    }
                    BlockState below = level.getBlockState(pos.below());
                    BlockState here = level.getBlockState(pos);
                    if (!(below.is(Blocks.SNOW) || below.is(Blocks.SNOW_BLOCK) || below.is(Blocks.GRASS_BLOCK) || below.is(Blocks.DIRT))
                        || (!here.isAir() && !here.canBeReplaced())) {
                        continue;
                    }
                    int snowScore = 0;
                    for (BlockPos scan : BlockPos.betweenClosed(pos.offset(-5, -2, -5), pos.offset(5, 1, 5))) {
                        BlockState state = level.getBlockState(scan);
                        if (state.is(Blocks.SNOW) || state.is(Blocks.SNOW_BLOCK) || state.is(Blocks.POWDER_SNOW)) {
                            snowScore += 12;
                        }
                    }
                    int score = snowScore - Math.abs(wx - cx) - Math.abs(wz - cz);
                    if (score > bestScore) {
                        bestScore = score;
                        best = pos.immutable();
                    }
                }
            }
            return best;
        }

        private static boolean hasNeighbor(ServerLevel level, BlockPos pos, Block block) {
            for (BlockPos candidate : BlockPos.betweenClosed(pos.offset(-2, -4, -2), pos.offset(2, 1, 2))) {
                if (level.getBlockState(candidate).is(block)) {
                    return true;
                }
            }
            return false;
        }

        private BlockPos findNonAirCenter(ServerLevel level, BlockPos min, Vec3i size) {
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            int cx = min.getX() + size.getX() / 2;
            int cz = min.getZ() + size.getZ() / 2;
            for (int r = 0; r < Math.max(size.getX(), size.getZ()); r++) {
                for (int y = size.getY() - 1; y >= 0; y--) {
                    for (int dz = -r; dz <= r; dz++) {
                        for (int dx = -r; dx <= r; dx++) {
                            if (Math.abs(dx) != r && Math.abs(dz) != r) {
                                continue;
                            }
                            pos.set(cx + dx, min.getY() + y, cz + dz);
                            if (inside(min, size, pos) && !level.getBlockState(pos).isAir()) {
                                return pos.immutable();
                            }
                        }
                    }
                }
            }
            return null;
        }

        private BlockPos findTallObsidianPillarTop(ServerLevel level, BlockPos min, Vec3i size) {
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            BlockPos best = null;
            int bestHeight = 0;
            for (int z = 0; z < size.getZ(); z++) {
                for (int x = 0; x < size.getX(); x++) {
                    int run = 0;
                    int topY = -1;
                    for (int y = 0; y < size.getY(); y++) {
                        pos.set(min.getX() + x, min.getY() + y, min.getZ() + z);
                        if (level.getBlockState(pos).is(Blocks.OBSIDIAN)) {
                            run++;
                            topY = y;
                        } else {
                            if (run > bestHeight && run > 20) {
                                bestHeight = run;
                                best = new BlockPos(min.getX() + x, min.getY() + topY, min.getZ() + z);
                            }
                            run = 0;
                        }
                    }
                    if (run > bestHeight && run > 20) {
                        bestHeight = run;
                        best = new BlockPos(min.getX() + x, min.getY() + topY, min.getZ() + z);
                    }
                }
            }
            return best;
        }

        private BlockPos findCrystalPosition(ServerLevel level, BlockPos min, Vec3i size, BlockPos pillarTop) {
            BlockPos best = null;
            int bestScore = Integer.MAX_VALUE;
            for (BlockPos p : BlockPos.betweenClosed(pillarTop.offset(-5, -1, -5), pillarTop.offset(5, 8, 5))) {
                if (!inside(min, size, p)) {
                    continue;
                }
                if (level.getBlockState(p).is(Blocks.BEDROCK)) {
                    int score = Math.abs(p.getX() - pillarTop.getX()) + Math.abs(p.getZ() - pillarTop.getZ()) + Math.abs(p.getY() - pillarTop.getY());
                    if (score < bestScore) {
                        bestScore = score;
                        best = p.immutable();
                    }
                }
            }
            return best == null ? pillarTop.offset(0, 2, 0) : best.above();
        }

        private List<BlockPos> findGeneratedCrystalPositions(ServerLevel level, BlockPos min, Vec3i size) {
            List<BlockPos> positions = new ArrayList<>(10);
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            for (int y = 1; y < size.getY(); y++) {
                for (int z = 0; z < size.getZ(); z++) {
                    for (int x = 0; x < size.getX(); x++) {
                        pos.set(min.getX() + x, min.getY() + y, min.getZ() + z);
                        int radiusSqr = pos.getX() * pos.getX() + pos.getZ() * pos.getZ();
                        if (radiusSqr < 25 * 25 || radiusSqr > 55 * 55) {
                            continue;
                        }
                        if (level.getBlockState(pos).is(Blocks.BEDROCK)
                            && level.getBlockState(pos.below()).is(Blocks.OBSIDIAN)) {
                            positions.add(pos.above().immutable());
                        }
                    }
                }
            }
            return positions;
        }

        private static BlockPos findShortestCrystalPosition(List<BlockPos> crystalPositions) {
            BlockPos shortest = crystalPositions.get(0);
            for (BlockPos candidate : crystalPositions) {
                if (candidate.getY() < shortest.getY()) {
                    shortest = candidate;
                }
            }
            return shortest;
        }

        private static List<BlockPos> crystalPillarTops(List<BlockPos> crystalPositions) {
            List<BlockPos> pillarTops = new ArrayList<>(crystalPositions.size());
            for (BlockPos crystalPos : crystalPositions) {
                pillarTops.add(crystalPos.below(2));
            }
            return pillarTops;
        }

        private static void addRemainingEndCrystals(
            Mutations mutations,
            List<BlockPos> crystalPositions,
            BlockPos destroyedCrystal
        ) {
            for (BlockPos crystalPos : crystalPositions) {
                if (!crystalPos.equals(destroyedCrystal)) {
                    mutations.addEntity(endCrystalAt(crystalPos));
                }
            }
        }

        private static void addRemainingEndCrystals(
            Mutations mutations,
            List<BlockPos> crystalPositions,
            List<BlockPos> destroyedCrystals
        ) {
            Set<BlockPos> destroyed = new HashSet<>(destroyedCrystals);
            for (BlockPos crystalPos : crystalPositions) {
                if (!destroyed.contains(crystalPos)) {
                    mutations.addEntity(endCrystalAt(crystalPos));
                }
            }
        }

        private boolean endSpawnPlatformLooksBuried(ServerLevel level, Mutations mutations) {
            int blocked = 0;
            int samples = 0;
            BlockPos.MutableBlockPos p = new BlockPos.MutableBlockPos();
            for (int y = 50; y <= 54; y++) {
                for (int z = -5; z <= 5; z++) {
                    for (int x = 103; x <= 112; x++) {
                        p.set(x, y, z);
                        BlockState state = mutations.blocks.getOrDefault(p, level.getBlockState(p));
                        if (!state.isAir() && state.isSolid()) {
                            blocked++;
                        }
                        samples++;
                    }
                }
            }
            return blocked > samples / 5;
        }

        private void applyEndSpawnPlatformEgress(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int blastCount
        ) {
            if (!inside(min, size, END_SPAWN_PLATFORM_ORIGIN) || !endSpawnPlatformLooksBuried(level, mutations)) {
                return;
            }

            for (int i = 0; i < blastCount; i++) {
                double t = blastCount <= 1 ? 1.0 : (double)i / (double)(blastCount - 1);
                int cx = 104 + (int)Math.round(t * 25.0);
                int cy = 51 + (int)Math.round(t * 13.0) + rng.nextInt(3) - 1;
                int cz = (int)Math.round(Math.sin(t * Math.PI * 1.35) * 5.0) + rng.nextInt(3) - 1;
                double rx = 4.0 + rng.nextDouble() * 2.5 + t * 2.0;
                double ry = 3.0 + rng.nextDouble() * 2.0 + t * 1.5;
                double rz = 3.0 + rng.nextDouble() * 2.5;
                carveReplayBlastPocket(level, min, size, mutations, new BlockPos(cx, cy, cz), rx, ry, rz, rng);
            }

            // Keep a rough low tunnel connecting the vanilla-cleared platform air pocket
            // to the first blast so the route is visibly traversable, not a detached cave.
            for (int x = 103; x <= 130; x++) {
                double t = (x - 103) / 27.0;
                int cy = 51 + (int)Math.round(t * 10.0);
                int cz = (int)Math.round(Math.sin(t * Math.PI * 1.25) * 4.0);
                for (BlockPos p : BlockPos.betweenClosed(new BlockPos(x, cy - 2, cz - 2),
                                                         new BlockPos(x, cy + 2, cz + 2))) {
                    if (!inside(min, size, p) || endSpawnPlatformState(p) != null) {
                        continue;
                    }
                    double d = Math.sqrt(Math.pow((p.getY() - cy) / 2.2, 2.0)
                                       + Math.pow((p.getZ() - cz) / 2.2, 2.0));
                    if (d <= 1.0 + rng.nextDouble() * 0.25 && canDragonOrBlastRemove(level, mutations, p)) {
                        mutations.set(p, Blocks.AIR.defaultBlockState());
                    }
                }
            }
        }

        private void carveReplayBlastPocket(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos center,
            double rx,
            double ry,
            double rz,
            Rng rng
        ) {
            int minX = (int)Math.floor(center.getX() - rx - 1.0);
            int maxX = (int)Math.ceil(center.getX() + rx + 1.0);
            int minY = (int)Math.floor(center.getY() - ry - 1.0);
            int maxY = (int)Math.ceil(center.getY() + ry + 1.0);
            int minZ = (int)Math.floor(center.getZ() - rz - 1.0);
            int maxZ = (int)Math.ceil(center.getZ() + rz + 1.0);
            for (BlockPos p : BlockPos.betweenClosed(new BlockPos(minX, minY, minZ), new BlockPos(maxX, maxY, maxZ))) {
                if (!inside(min, size, p) || endSpawnPlatformState(p) != null) {
                    continue;
                }
                double nx = (p.getX() - center.getX()) / rx;
                double ny = (p.getY() - center.getY()) / ry;
                double nz = (p.getZ() - center.getZ()) / rz;
                double noise = 0.80 + rng.nextDouble() * 0.35;
                if (nx * nx + ny * ny + nz * nz <= noise && canDragonOrBlastRemove(level, mutations, p)) {
                    mutations.set(p, Blocks.AIR.defaultBlockState());
                }
            }
        }

        private boolean canDragonOrBlastRemove(ServerLevel level, Mutations mutations, BlockPos p) {
            BlockState state = mutations.blocks.getOrDefault(p, level.getBlockState(p));
            return !state.isAir()
                && !state.is(Blocks.OBSIDIAN)
                && !state.is(Blocks.BEDROCK)
                && !state.is(Blocks.END_PORTAL)
                && !state.is(Blocks.END_PORTAL_FRAME);
        }

        private void buildMessyEndermanRoute(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos pillarTop,
            BlockPos crystalPos,
            boolean lateStage
        ) {
            long seed = this.options.seed ^ 0x5EEDC0DEL;
            applyEndSpawnPlatformEgress(level, min, size, mutations, new Rng(seed ^ 0xE65E551L), lateStage ? 4 : 2);

            // Replay 07 starts with replay 06's deposits, then adds more. Separate
            // RNG streams keep the early geography stable across both snapshots.
            scatterEndermanPlacements(level, min, size, mutations, new Rng(seed ^ 0x101L), pillarTop, 26000, 3);
            buildEndermanRubbleMounds(level, min, size, mutations, new Rng(seed ^ 0x202L), 900);
            buildEndermanDeepDrifts(level, min, size, mutations, new Rng(seed ^ 0x303L), 130);
            buildBuriedCrystalReachability(level, min, size, mutations, new Rng(seed ^ 0x404L), pillarTop, crystalPos);
            applyDragonBreakage(level, min, size, mutations, new Rng(seed ^ 0x505L), 8);

            if (lateStage) {
                scatterEndermanPlacements(level, min, size, mutations, new Rng(seed ^ 0x606L), pillarTop, 6000, 3);
                buildEndermanRubbleMounds(level, min, size, mutations, new Rng(seed ^ 0x707L), 300);
                buildEndermanDeepDrifts(level, min, size, mutations, new Rng(seed ^ 0x808L), 50);
                applyDragonBreakage(level, min, size, mutations, new Rng(seed ^ 0x909L), 10);
            }
            addEndermenOnIsland(
                level,
                min,
                size,
                mutations,
                new Rng(seed ^ (lateStage ? 0xB0BL : 0xA0AL)),
                lateStage ? 24 : 18
            );
        }

        private void buildAllCrystalApproaches(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            List<BlockPos> crystalPositions,
            BlockPos existingRouteCrystal
        ) {
            long seed = this.options.seed ^ 0xA11C7A1L;
            for (BlockPos crystalPos : crystalPositions) {
                if (crystalPos.equals(existingRouteCrystal)) {
                    continue;
                }
                buildMessyCrystalButtress(
                    level,
                    min,
                    size,
                    mutations,
                    new Rng(seed ^ crystalPos.asLong()),
                    crystalPos.below(2),
                    crystalPos
                );
            }
        }

        private void ensurePostBlastCrystalReachability(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            List<BlockPos> crystalPositions,
            Rng rng
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            for (BlockPos crystalPos : crystalPositions) {
                int highestNearby = Integer.MIN_VALUE;
                for (int dz = -11; dz <= 11; dz++) {
                    for (int dx = -11; dx <= 11; dx++) {
                        if (dx * dx + dz * dz > 11 * 11) {
                            continue;
                        }
                        BlockPos surface = topGroundedEndermanSurface(
                            level,
                            min,
                            size,
                            mutations,
                            podiumOrigin,
                            crystalPos.getX() + dx,
                            crystalPos.getZ() + dz,
                            crystalPos.getY() - 3
                        );
                        if (surface != null) {
                            highestNearby = Math.max(highestNearby, surface.getY());
                        }
                    }
                }
                if (highestNearby < crystalPos.getY() - 6) {
                    buildNaturalCrystalShoulder(level, min, size, mutations, rng, crystalPos);
                }
            }
        }

        private void buildSnowGolemCreationScene(ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, BlockPos surface) {
            Rng rng = new Rng(this.options.seed ^ surface.asLong() ^ 0x51A0B10CL);
            for (BlockPos p : BlockPos.betweenClosed(surface.offset(-5, -1, -5), surface.offset(5, 0, 5))) {
                if (!inside(min, size, p)) {
                    continue;
                }
                double dist = Math.sqrt(p.distSqr(surface));
                if (dist <= 4.8 && rng.nextInt(5) != 0) {
                    mutations.set(p, Blocks.SNOW_BLOCK.defaultBlockState());
                }
            }
            // The two snow blocks and carved pumpkin that formed the golem are gone after vanilla construction.
            mutations.set(surface, Blocks.AIR.defaultBlockState());
            mutations.set(surface.above(), Blocks.AIR.defaultBlockState());
            mutations.set(surface.above(2), Blocks.AIR.defaultBlockState());

            for (int i = 0; i < 28; i++) {
                BlockPos p = surface.offset(rng.nextInt(31) - 15, rng.nextInt(4) - 1, rng.nextInt(31) - 15);
                if (!inside(min, size, p)) {
                    continue;
                }
                BlockState support = mutations.getGlobal(level, min, p.below());
                if (support == null) {
                    support = level.getBlockState(p.below());
                }
                if (support.isSolid() && rng.nextInt(3) != 0) {
                    mutations.set(p, i % 9 == 0 ? Blocks.CARVED_PUMPKIN.defaultBlockState() : Blocks.SNOW_BLOCK.defaultBlockState());
                }
            }

            mutations.addEntity(simpleMob("minecraft:snow_golem", surface.offset(0, 0, 0), 0.0F, false));
            mutations.addEntity(endermanAt(surface.offset(3, 0, -2), null));
        }

        private void buildEndDragonTntScene(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos pillarTop,
            BlockPos crystalPos,
            List<BlockPos> crystalPositions,
            boolean includeActiveDragon
        ) {
            // The dragon fight occurs after the crystal-route snapshots, so begin
            // from that same accumulated physical state instead of a sparse reset.
            buildMessyEndermanRoute(level, min, size, mutations, pillarTop, crystalPos, true);
            buildAllCrystalApproaches(level, min, size, mutations, crystalPositions, crystalPos);
            applyAllCrystalExplosions(level, min, size, mutations, crystalPositions);
            scatterPillarPlacements(
                level,
                min,
                size,
                mutations,
                crystalPositions,
                new Rng(this.options.seed ^ 0xB10C708L),
                18
            );

            Rng rng = new Rng(this.options.seed ^ 0xD4A60B1EL);
            BlockPos center = new BlockPos(0, 72, 0);
            for (int i = 0; i < 18; i++) {
                BlockPos support = topSolidOrPlaced(
                    level,
                    min,
                    size,
                    mutations,
                    center.getX() + rng.nextInt(35) - 17,
                    center.getZ() + rng.nextInt(35) - 17,
                    66,
                    min.getY() + size.getY() - 8
                );
                if (support == null) {
                    continue;
                }
                BlockPos p = support.above();
                if (inside(min, size, p) && currentBlockState(level, mutations, p).isAir()) {
                    mutations.set(p, rng.nextInt(3) == 0 ? Blocks.TNT.defaultBlockState() : weightedEndermanCarryBlock(rng));
                }
            }
            applyExplosion(level, min, size, mutations, center.offset(8, 4, -6), 5.5, false);
            softenEndermanPlacementProfile(
                level,
                min,
                size,
                mutations,
                new Rng(this.options.seed ^ 0x50F708L),
                List.of(),
                18000
            );
            ensurePostBlastCrystalReachability(
                level,
                min,
                size,
                mutations,
                crystalPositions,
                new Rng(this.options.seed ^ 0xF1A708L)
            );
            applyDragonBreakage(level, min, size, mutations, rng, 14);
            if (includeActiveDragon) {
                mutations.addEntity(simpleMob("minecraft:ender_dragon", center.offset(14, 9, -6), 225.0F, false));
            }
            addEndermenOnIsland(level, min, size, mutations, rng, 20);
        }

        private void applyAllCrystalExplosions(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            List<BlockPos> crystalPositions
        ) {
            for (BlockPos crystalPos : crystalPositions) {
                applyCrystalExplosion(level, min, size, mutations, crystalPos);
            }
        }

        private void applyCrystalExplosion(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos crystalPos
        ) {
            // EndCrystal.hurtServer uses a strength-6 block-damaging explosion.
            applyExplosion(level, min, size, mutations, crystalPos, 6.0, false);
        }

        private void scatterPillarPlacements(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            List<BlockPos> crystalPositions,
            Rng rng,
            int placementsPerPillar
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            for (BlockPos crystalPos : crystalPositions) {
                int placed = 0;
                List<BlockPos> exposedObsidianTargets = new ArrayList<>();
                for (int dz = -6; dz <= 6; dz++) {
                    for (int dx = -6; dx <= 6; dx++) {
                        if (dx * dx + dz * dz > 40) {
                            continue;
                        }
                        int x = crystalPos.getX() + dx;
                        int z = crystalPos.getZ() + dz;
                        for (int y = crystalPos.getY() + 6; y >= crystalPos.getY() - 12; y--) {
                            BlockPos support = new BlockPos(x, y, z);
                            if (!currentBlockState(level, mutations, support).is(Blocks.OBSIDIAN)) {
                                continue;
                            }
                            BlockPos target = support.above();
                            if (canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                                exposedObsidianTargets.add(target);
                            }
                            break;
                        }
                    }
                }

                int directTarget = Math.min(6, Math.max(3, placementsPerPillar / 3));
                while (placed < directTarget && !exposedObsidianTargets.isEmpty()) {
                    int index = rng.nextInt(exposedObsidianTargets.size());
                    BlockPos target = exposedObsidianTargets.remove(index);
                    if (canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                        mutations.set(target, weightedEndermanCarryBlock(rng));
                        placed++;
                    }
                }

                int attempts = Math.max(120, placementsPerPillar * 10);
                for (int attempt = 0; attempt < attempts && placed < placementsPerPillar; attempt++) {
                    int dx = rng.nextInt(13) - 6;
                    int dz = rng.nextInt(13) - 6;
                    if (dx * dx + dz * dz > 40) {
                        continue;
                    }
                    BlockPos support = topSolidOrPlaced(
                        level,
                        min,
                        size,
                        mutations,
                        crystalPos.getX() + dx,
                        crystalPos.getZ() + dz,
                        crystalPos.getY() - 10,
                        crystalPos.getY() + 8
                    );
                    if (support == null) {
                        continue;
                    }
                    BlockPos target = support.above();
                    if (!canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                        continue;
                    }
                    mutations.set(target, weightedEndermanCarryBlock(rng));
                    placed++;
                    if (rng.nextInt(100) < 14) {
                        BlockPos second = target.above();
                        if (canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, second)) {
                            mutations.set(second, weightedEndermanCarryBlock(rng));
                            placed++;
                        }
                    }
                }
            }
        }

        private void scatterEndermanPlacements(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos focus,
            int count,
            int nearFocusPercent
        ) {
            List<BlockPos> islandGround = collectEndIslandGround(level, min, size);
            if (islandGround.isEmpty()) {
                return;
            }
            int placedBlocks = 0;
            int attempts = count * 20;
            for (int i = 0; i < attempts && placedBlocks < count; i++) {
                BlockPos support;
                if (rng.nextInt(100) < nearFocusPercent) {
                    int radius = 56;
                    support = topEndIslandGroundOnly(
                        level,
                        min,
                        size,
                        focus.getX() + rng.nextInt(radius * 2 + 1) - radius,
                        focus.getZ() + rng.nextInt(radius * 2 + 1) - radius,
                        END_MAIN_SURFACE_MIN_Y,
                        END_MAIN_SURFACE_MAX_Y
                    );
                } else {
                    support = islandGround.get(rng.nextInt(islandGround.size()));
                }
                if (support == null || support.getY() < END_EXPOSED_SURFACE_MIN_Y) {
                    continue;
                }

                int stackHeight = 1;
                if (rng.nextInt(100) < 10) {
                    stackHeight++;
                }
                if (rng.nextInt(1000) < 8) {
                    stackHeight++;
                }
                for (int y = 1; y <= stackHeight; y++) {
                    BlockPos p = support.above(y);
                    if (!canPlaceEndermanBlock(level, min, size, mutations, p)) {
                        break;
                    }
                    mutations.set(p, weightedEndermanCarryBlock(rng));
                    placedBlocks++;
                    if (placedBlocks >= count) {
                        break;
                    }
                }

                if (rng.nextInt(100) < 4) {
                    BlockPos shelfBase = support.above(stackHeight);
                    for (int arm = 0; arm < 1 + rng.nextInt(3); arm++) {
                        BlockPos p = shelfBase.offset(rng.nextInt(5) - 2, 0, rng.nextInt(5) - 2);
                        if (inside(min, size, p) && currentBlockState(level, mutations, p).isAir()
                            && currentBlockState(level, mutations, p.below()).isSolid()) {
                            mutations.set(p, weightedEndermanCarryBlock(rng));
                            placedBlocks++;
                            if (placedBlocks >= count) {
                                break;
                            }
                        }
                    }
                }
            }
        }

        private void scatterLowerEndIslandPlacements(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int count
        ) {
            List<BlockPos> candidates = new ArrayList<>();
            int maxY = Math.min(min.getY() + size.getY() - 5, 104);
            int lowerLimit = min.getY() + 2;

            for (int z = min.getZ() + 2; z < min.getZ() + size.getZ() - 2; z++) {
                for (int x = min.getX() + 2; x < min.getX() + size.getX() - 2; x++) {
                    for (int y = lowerLimit; y <= maxY; y++) {
                        BlockPos support = new BlockPos(x, y, z);
                        BlockState supportState = currentBlockState(level, mutations, support);
                        if (supportState.isAir()
                            || supportState.is(Blocks.BEDROCK)
                            || !supportState.isCollisionShapeFullBlock(level, support)) {
                            continue;
                        }

                        BlockPos target = support.above();
                        if (!currentBlockState(level, mutations, target).isAir()
                            || !currentBlockState(level, mutations, target.above()).isAir()) {
                            continue;
                        }

                        boolean roofed = false;
                        int roofTop = Math.min(maxY, y + 24);
                        for (int roofY = y + 3; roofY <= roofTop; roofY++) {
                            if (!currentBlockState(level, mutations, new BlockPos(x, roofY, z)).isAir()) {
                                roofed = true;
                                break;
                            }
                        }
                        if (roofed || y <= 56) {
                            candidates.add(support);
                        }
                    }
                }
            }

            if (candidates.isEmpty()) {
                return;
            }

            int placed = 0;
            int attempts = count * 24;
            for (int attempt = 0; attempt < attempts && placed < count; attempt++) {
                BlockPos support = candidates.get(rng.nextInt(candidates.size()));
                BlockPos target = support.above();
                if (!canPlaceEndermanBlock(level, min, size, mutations, target)) {
                    continue;
                }
                mutations.set(target, weightedEndermanCarryBlock(rng));
                placed++;

                if (rng.nextInt(100) < 6) {
                    BlockPos second = target.above();
                    if (canPlaceEndermanBlock(level, min, size, mutations, second)) {
                        mutations.set(second, weightedEndermanCarryBlock(rng));
                        placed++;
                    }
                }
            }
        }

        private void buildNearCrystalAccumulation(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos pillarTop,
            BlockPos crystalPos,
            int count
        ) {
            int placed = 0;
            int attempts = count * 18;
            for (int i = 0; i < attempts && placed < count; i++) {
                int radius = 34 + rng.nextInt(18);
                double angle = rng.nextDouble() * Math.PI * 2.0;
                int x = pillarTop.getX() + (int)Math.round(Math.cos(angle) * radius) + rng.nextInt(9) - 4;
                int z = pillarTop.getZ() + (int)Math.round(Math.sin(angle) * radius) + rng.nextInt(9) - 4;
                BlockPos support = topEndIslandGroundOnly(
                    level,
                    min,
                    size,
                    x,
                    z,
                    END_MAIN_SURFACE_MIN_Y,
                    END_MAIN_SURFACE_MAX_Y
                );
                if (support == null) {
                    continue;
                }
                int target = Math.min(crystalPos.getY() - 2, support.getY() + 2 + rng.nextInt(18));
                if (rng.nextInt(100) < 4) {
                    target = Math.min(crystalPos.getY() - 2, support.getY() + 24 + rng.nextInt(44));
                }
                for (int y = support.getY() + 1; y <= target && placed < count; y++) {
                    BlockPos p = new BlockPos(x, y, z);
                    if (!canPlaceEndermanBlock(level, min, size, mutations, p)) {
                        break;
                    }
                    mutations.set(p, weightedEndermanCarryBlock(rng));
                    placed++;
                }
            }
        }

        private void buildEndermanRubbleMounds(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int moundCount
        ) {
            List<BlockPos> ground = collectEndIslandGround(level, min, size);
            if (ground.isEmpty()) {
                return;
            }
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);

            for (int i = 0; i < moundCount; i++) {
                BlockPos center = ground.get(rng.nextInt(ground.size()));
                int radius = 2 + rng.nextInt(7);
                int peak = 1 + rng.nextInt(4);
                if (rng.nextInt(100) < 12) {
                    radius += 3 + rng.nextInt(5);
                    peak += 2 + rng.nextInt(4);
                }

                for (int dz = -radius; dz <= radius; dz++) {
                    for (int dx = -radius; dx <= radius; dx++) {
                        double dist = Math.sqrt(dx * dx + dz * dz);
                        if (dist > radius + rng.nextDouble() * 0.9) {
                            continue;
                        }
                        int x = center.getX() + dx;
                        int z = center.getZ() + dz;
                        BlockPos support = topGroundedEndermanSurface(
                            level,
                            min,
                            size,
                            mutations,
                            podiumOrigin,
                            x,
                            z,
                            END_ACCUMULATION_MAX_Y
                        );
                        if (support == null) {
                            continue;
                        }

                        double falloff = Math.max(0.0, 1.0 - dist / (radius + 0.75));
                        int targetHeight = (int)Math.round(peak * falloff + rng.nextDouble() * 1.4 - 0.45);
                        if (targetHeight <= 0 || rng.nextInt(100) < 18) {
                            continue;
                        }
                        placeSupportedStack(level, min, size, mutations, rng, support.above(), targetHeight);
                    }
                }
            }
        }

        private void buildEndermanDeepDrifts(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int driftCount
        ) {
            List<BlockPos> ground = collectEndIslandGround(level, min, size);
            if (ground.isEmpty()) {
                return;
            }
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);

            for (int i = 0; i < driftCount; i++) {
                BlockPos center = ground.get(rng.nextInt(ground.size()));
                int radiusX = 9 + rng.nextInt(18);
                int radiusZ = 7 + rng.nextInt(15);
                int peak = 4 + rng.nextInt(10);
                double rotation = rng.nextDouble() * Math.PI * 2.0;
                double cos = Math.cos(rotation);
                double sin = Math.sin(rotation);

                for (int dz = -radiusZ - 2; dz <= radiusZ + 2; dz++) {
                    for (int dx = -radiusX - 2; dx <= radiusX + 2; dx++) {
                        double rx = dx * cos - dz * sin;
                        double rz = dx * sin + dz * cos;
                        double norm = (rx * rx) / (radiusX * radiusX) + (rz * rz) / (radiusZ * radiusZ);
                        if (norm > 1.0 + rng.nextDouble() * 0.18) {
                            continue;
                        }
                        int x = center.getX() + dx;
                        int z = center.getZ() + dz;
                        BlockPos support = topGroundedEndermanSurface(
                            level,
                            min,
                            size,
                            mutations,
                            podiumOrigin,
                            x,
                            z,
                            END_ACCUMULATION_MAX_Y
                        );
                        if (support == null) {
                            continue;
                        }

                        double falloff = Math.max(0.0, 1.0 - Math.sqrt(Math.max(0.0, norm)));
                        int targetHeight = (int)Math.round(1.0 + peak * falloff + rng.nextDouble() * 3.0 - 1.2);
                        if (targetHeight <= 0 || rng.nextInt(100) < 10) {
                            continue;
                        }
                        placeSupportedStack(level, min, size, mutations, rng, support.above(), targetHeight);
                    }
                }
            }
        }

        private void buildBuriedCrystalReachability(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos pillarTop,
            BlockPos crystalPos
        ) {
            buildNaturalCrystalShoulder(level, min, size, mutations, rng, crystalPos);
        }

        private void buildMessyCrystalButtress(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos pillarTop,
            BlockPos crystalPos
        ) {
            buildNaturalCrystalShoulder(level, min, size, mutations, rng, crystalPos);
        }

        private void buildNaturalCrystalShoulder(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos crystalPos
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            double angle = rng.nextDouble() * Math.PI * 2.0;
            int offset = 7 + rng.nextInt(4);
            int centerX = crystalPos.getX() + (int)Math.round(Math.cos(angle) * offset);
            int centerZ = crystalPos.getZ() + (int)Math.round(Math.sin(angle) * offset);
            int peakY = crystalPos.getY() - 4;

            BlockPos centerSurface = topGroundedEndermanSurface(
                level,
                min,
                size,
                mutations,
                podiumOrigin,
                centerX,
                centerZ,
                peakY
            );
            int centerY = centerSurface == null ? 86 : centerSurface.getY();
            int requiredRise = Math.max(0, peakY - centerY);
            int radius = Math.min(58, Math.max(24, 16 + requiredRise * 2));
            double phaseX = rng.nextDouble() * Math.PI * 2.0;
            double phaseZ = rng.nextDouble() * Math.PI * 2.0;

            for (int dz = -radius; dz <= radius; dz++) {
                for (int dx = -radius; dx <= radius; dx++) {
                    double dist = Math.sqrt(dx * dx + dz * dz);
                    if (dist > radius) {
                        continue;
                    }
                    int x = centerX + dx;
                    int z = centerZ + dz;
                    BlockPos support = topGroundedEndermanSurface(
                        level,
                        min,
                        size,
                        mutations,
                        podiumOrigin,
                        x,
                        z,
                        peakY
                    );
                    if (support == null) {
                        continue;
                    }

                    double lowFrequencyNoise =
                        Math.sin(x * 0.13 + phaseX) * 0.8
                        + Math.cos(z * 0.11 + phaseZ) * 0.7
                        + Math.sin((x + z) * 0.065 + phaseX - phaseZ) * 0.5;
                    int riseBudget = (int)Math.floor((radius - dist) * 0.55 + lowFrequencyNoise);
                    if (riseBudget <= 0) {
                        continue;
                    }
                    int localCeiling = peakY + 2
                        - (int)Math.floor(dist * 0.14)
                        + (int)Math.round(lowFrequencyNoise * 1.5);
                    int targetY = Math.min(localCeiling, support.getY() + riseBudget);
                    if (targetY > support.getY()) {
                        placeSupportedStack(
                            level,
                            min,
                            size,
                            mutations,
                            rng,
                            support.above(),
                            targetY - support.getY()
                        );
                    }
                }
            }
        }

        private int placeSupportedStack(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos first,
            int maxHeight
        ) {
            int placed = 0;
            for (int y = 0; y < maxHeight; y++) {
                BlockPos p = first.above(y);
                if (!canPlaceEndermanBlock(level, min, size, mutations, p)) {
                    break;
                }
                mutations.set(p, weightedEndermanCarryBlock(rng));
                placed++;
            }
            return placed;
        }

        private void applyDragonBreakage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int passes
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            for (int pass = 0; pass < passes; pass++) {
                double radius = 24.0 + rng.nextDouble() * 70.0;
                double angle = rng.nextDouble() * Math.PI * 2.0;
                double arc = (0.75 + rng.nextDouble() * 1.65) * Math.PI * (rng.nextInt(2) == 0 ? 1.0 : -1.0);
                double baseY = 70.0 + rng.nextDouble() * 42.0;
                double yWave = 4.0 + rng.nextDouble() * 16.0;
                int steps = 52 + rng.nextInt(54);
                double previousX = Math.cos(angle) * radius;
                double previousZ = Math.sin(angle) * radius;

                for (int step = 0; step < steps; step++) {
                    double t = (double)step / (double)Math.max(1, steps - 1);
                    double localAngle = angle + arc * t + Math.sin(t * Math.PI * 2.0 + pass) * 0.18;
                    double localRadius = radius + Math.sin(t * Math.PI * 1.3 + pass * 0.7) * (6.0 + rng.nextDouble() * 14.0);
                    if (pass % 5 == 0) {
                        localRadius = 10.0 + 52.0 * Math.sin(t * Math.PI);
                    }

                    double x = Math.cos(localAngle) * localRadius;
                    double z = Math.sin(localAngle) * localRadius;
                    double y = baseY + Math.sin(t * Math.PI * 2.0 + pass * 1.31) * yWave;
                    if (pass % 4 == 0) {
                        y = 66.0 + Math.sin(t * Math.PI) * (16.0 + rng.nextDouble() * 14.0);
                    }

                    double yaw = Math.atan2(x - previousX, -(z - previousZ));
                    carveDragonParts(level, min, size, mutations, x, y, z, yaw);
                    previousX = x;
                    previousZ = z;
                }
            }
            if (podiumOrigin != null) {
                int recentPerches = Math.max(4, Math.min(18, passes));
                applyDragonPerchBreakage(level, min, size, mutations, rng, podiumOrigin, recentPerches);
                applyDragonTakeoffBreakage(level, min, size, mutations, rng, podiumOrigin, recentPerches * 4);
                applyLongTermPodiumErosion(level, min, size, mutations, rng, podiumOrigin);
            }
        }

        private void applyDragonPerchBreakage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos podiumOrigin,
            int recentPerches
        ) {
            for (int pass = 0; pass < recentPerches; pass++) {
                double approachAngle = rng.nextDouble() * Math.PI * 2.0;
                double startRadius = 34.0 + rng.nextDouble() * 24.0;
                double endRadius = 2.5 + rng.nextDouble() * 3.5;
                double startY = podiumOrigin.getY() + 25.0 + rng.nextDouble() * 18.0;
                double endY = podiumOrigin.getY() + 7.0 + rng.nextDouble() * 2.5;
                double bend = (rng.nextDouble() - 0.5) * 0.9;
                int steps = 34 + rng.nextInt(20);
                double previousX = podiumOrigin.getX() + Math.cos(approachAngle) * startRadius;
                double previousZ = podiumOrigin.getZ() + Math.sin(approachAngle) * startRadius;

                for (int step = 0; step < steps; step++) {
                    double t = (double)step / (double)Math.max(1, steps - 1);
                    double eased = t * t * (3.0 - 2.0 * t);
                    double localAngle = approachAngle
                        + bend * Math.sin(t * Math.PI)
                        + Math.sin(t * Math.PI * 3.0 + pass) * 0.08;
                    double localRadius = startRadius
                        + (endRadius - startRadius) * eased
                        + Math.sin(t * Math.PI * 2.0 + pass * 0.8) * 1.4;
                    double x = podiumOrigin.getX() + Math.cos(localAngle) * localRadius;
                    double z = podiumOrigin.getZ() + Math.sin(localAngle) * localRadius;
                    double verticalEased = t * t * t;
                    double y = startY
                        + (endY - startY) * verticalEased
                        + Math.sin(t * Math.PI * 2.0 + pass * 1.3) * 1.8;
                    double yaw = Math.atan2(x - previousX, -(z - previousZ));
                    carveDragonParts(level, min, size, mutations, x, y, z, yaw);
                    previousX = x;
                    previousZ = z;
                }

                double turnDirection = rng.nextInt(2) == 0 ? 1.0 : -1.0;
                double turnStart = approachAngle + Math.PI;
                double turnRadius = 4.0 + rng.nextDouble() * 3.0;
                int turnSteps = 9 + rng.nextInt(7);
                for (int step = 0; step < turnSteps; step++) {
                    double t = (double)step / (double)Math.max(1, turnSteps - 1);
                    double localAngle = turnStart + turnDirection * t * (0.45 + rng.nextDouble() * 0.25) * Math.PI;
                    double x = podiumOrigin.getX() + Math.cos(localAngle) * turnRadius;
                    double z = podiumOrigin.getZ() + Math.sin(localAngle) * turnRadius;
                    double y = podiumOrigin.getY() + 7.0 + Math.sin(t * Math.PI) * 2.5;
                    double yaw = localAngle + turnDirection * Math.PI / 2.0;
                    carveDragonParts(level, min, size, mutations, x, y, z, yaw);
                }
            }
        }

        private void applyRecentPerchBreakage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            int recentPerches
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            if (podiumOrigin != null) {
                applyDragonPerchBreakage(level, min, size, mutations, rng, podiumOrigin, recentPerches);
                applyDragonTakeoffBreakage(level, min, size, mutations, rng, podiumOrigin, recentPerches * 4);
                applyLongTermPodiumErosion(level, min, size, mutations, rng, podiumOrigin);
            }
        }

        private void applyLongTermPodiumErosion(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos podiumOrigin
        ) {
            double edgePhase = rng.nextDouble() * Math.PI * 2.0;
            double heightPhase = rng.nextDouble() * Math.PI * 2.0;
            int maxY = min.getY() + size.getY() - 2;

            for (int dz = -38; dz <= 38; dz++) {
                for (int dx = -38; dx <= 38; dx++) {
                    double dist = Math.sqrt(dx * dx + dz * dz);
                    double angle = Math.atan2(dz, dx);
                    double edge = 32.0
                        + Math.sin(angle * 3.0 + edgePhase) * 3.5
                        + Math.cos(angle * 5.0 - edgePhase * 0.7) * 2.0;
                    if (dist > edge) {
                        continue;
                    }

                    int x = podiumOrigin.getX() + dx;
                    int z = podiumOrigin.getZ() + dz;
                    double roughness =
                        Math.sin(angle * 4.0 + heightPhase) * 1.4
                        + Math.cos((x + z) * 0.17 + heightPhase) * 1.1
                        + Math.sin(x * 0.29 - z * 0.23) * 0.7;
                    int allowedTop = podiumOrigin.getY() + 5
                        + (int)Math.floor(dist * 0.48 + roughness);

                    for (int y = allowedTop + 1; y <= maxY; y++) {
                        BlockPos p = new BlockPos(x, y, z);
                        if (!inside(min, size, p)) {
                            continue;
                        }
                        BlockState state = currentBlockState(level, mutations, p);
                        if (isDragonBreakableForReplay(state)) {
                            mutations.set(p, Blocks.AIR.defaultBlockState());
                        }
                    }
                }
            }
        }

        private void applyDragonTakeoffBreakage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos podiumOrigin,
            int takeoffs
        ) {
            for (int pass = 0; pass < takeoffs; pass++) {
                double angle = rng.nextDouble() * Math.PI * 2.0;
                double startRadius = 2.5 + rng.nextDouble() * 3.5;
                double targetRadius = 38.0 + rng.nextDouble() * 16.0;
                double startY = podiumOrigin.getY() + 7.0 + rng.nextDouble() * 3.0;
                double targetY = 102.0 + rng.nextDouble() * 20.0;
                double bend = (rng.nextDouble() - 0.5) * 0.22;
                int steps = 36 + rng.nextInt(18);

                double previousX = podiumOrigin.getX() + Math.cos(angle) * startRadius;
                double previousZ = podiumOrigin.getZ() + Math.sin(angle) * startRadius;
                for (int step = 0; step < steps; step++) {
                    double t = (double)step / (double)Math.max(1, steps - 1);
                    double horizontalEased = t * t * (3.0 - 2.0 * t);
                    double localAngle = angle
                        + bend * Math.sin(t * Math.PI)
                        + Math.sin(t * Math.PI * 2.0 + pass * 0.71) * 0.035;
                    double radius = startRadius + (targetRadius - startRadius) * horizontalEased;
                    double climb = Math.pow(t, 1.45);
                    double x = podiumOrigin.getX() + Math.cos(localAngle) * radius;
                    double z = podiumOrigin.getZ() + Math.sin(localAngle) * radius;
                    double y = startY
                        + (targetY - startY) * climb
                        + Math.sin(t * Math.PI * 2.0 + pass) * 1.25;
                    double yaw = Math.atan2(x - previousX, -(z - previousZ));
                    carveDragonParts(level, min, size, mutations, x, y, z, yaw);
                    previousX = x;
                    previousZ = z;
                }
            }
        }

        private void carveDragonParts(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            double x,
            double y,
            double z,
            double yaw
        ) {
            double sin = Math.sin(yaw);
            double cos = Math.cos(yaw);
            carveDragonAabb(level, min, size, mutations, x + sin * 0.5, y, z - cos * 0.5, 2.75, 1.65, 2.75);
            carveDragonAabb(level, min, size, mutations, x + sin * 5.5, y + 0.25, z - cos * 5.5, 1.75, 1.75, 1.75);
            carveDragonAabb(level, min, size, mutations, x + sin * 6.5, y + 0.35, z - cos * 6.5, 0.85, 0.85, 0.85);
        }

        private void carveDragonAabb(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            double centerX,
            double centerY,
            double centerZ,
            double halfX,
            double halfY,
            double halfZ
        ) {
            int minX = (int)Math.floor(centerX - halfX);
            int maxX = (int)Math.floor(centerX + halfX);
            int minY = (int)Math.floor(centerY - halfY);
            int maxY = (int)Math.floor(centerY + halfY);
            int minZ = (int)Math.floor(centerZ - halfZ);
            int maxZ = (int)Math.floor(centerZ + halfZ);
            for (int by = minY; by <= maxY; by++) {
                for (int bz = minZ; bz <= maxZ; bz++) {
                    for (int bx = minX; bx <= maxX; bx++) {
                        BlockPos p = new BlockPos(bx, by, bz);
                        if (!inside(min, size, p)) {
                            continue;
                        }
                        BlockState state = currentBlockState(level, mutations, p);
                        if (isDragonBreakableForReplay(state)) {
                            mutations.set(p, Blocks.AIR.defaultBlockState());
                        }
                    }
                }
            }
        }

        private static boolean isDragonBreakableForReplay(BlockState state) {
            return !state.isAir()
                && !state.is(BlockTags.DRAGON_TRANSPARENT)
                && !state.is(BlockTags.DRAGON_IMMUNE);
        }

        private List<BlockPos> collectEndIslandGround(ServerLevel level, BlockPos min, Vec3i size) {
            List<BlockPos> ground = new ArrayList<>();
            for (int z = 2; z < size.getZ() - 2; z++) {
                for (int x = 2; x < size.getX() - 2; x++) {
                    BlockPos support = topEndIslandGroundOrPlaced(
                        level,
                        min,
                        size,
                        Mutations.none(),
                        min.getX() + x,
                        min.getZ() + z,
                        min.getY() + 2,
                        min.getY() + size.getY() - 8
                    );
                    if (support != null && support.getY() >= END_EXPOSED_SURFACE_MIN_Y && support.getY() < 102) {
                        ground.add(support);
                    }
                }
            }
            return ground;
        }

        private void addEndermenOnIsland(ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, Rng rng, int count) {
            List<BlockPos> ground = collectEndIslandGround(level, min, size);
            if (ground.isEmpty()) {
                return;
            }
                for (int i = 0; i < count; i++) {
                BlockPos support = ground.get(rng.nextInt(ground.size()));
                BlockPos pos = support.above();
                if (inside(min, size, pos)) {
                    mutations.addEntity(endermanAt(pos, rng.nextInt(5) == 0 ? spongeBlockStateName(weightedEndermanCarryBlock(rng)) : null));
                }
            }
        }

        private static BlockState weightedEndermanCarryBlock(Rng rng) {
            int roll = rng.nextInt(1000000);
            if (roll < 575000) {
                return Blocks.DIRT.defaultBlockState();
            }
            if (roll < 765000) {
                return Blocks.GRASS_BLOCK.defaultBlockState();
            }
            if (roll < 872500) {
                return Blocks.GRAVEL.defaultBlockState();
            }
            if (roll < 947500) {
                return Blocks.SAND.defaultBlockState();
            }
            if (roll < 970000) {
                return Blocks.COARSE_DIRT.defaultBlockState();
            }
            if (roll < 982500) {
                return Blocks.ROOTED_DIRT.defaultBlockState();
            }
            if (roll < 988500) {
                return Blocks.RED_SAND.defaultBlockState();
            }
            if (roll < 989000) {
                return Blocks.MELON.defaultBlockState();
            }
            if (roll < 989100) {
                return Blocks.PUMPKIN.defaultBlockState();
            }
            if (roll < 989102) {
                return Blocks.CARVED_PUMPKIN.defaultBlockState();
            }
            if (roll < 989602) {
                return Blocks.CLAY.defaultBlockState();
            }
            if (roll < 989612) {
                return Blocks.TNT.defaultBlockState();
            }
            if (roll < 989862) {
                return Blocks.MUD.defaultBlockState();
            }
            return Blocks.DIRT.defaultBlockState();
        }

        private void applyTimeScaledEndermanTerrainChurn(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            double representedYears,
            String context
        ) {
            List<BlockPos> movableSources = collectExposedMovableTerrain(level, min, size, mutations, context);
            if (movableSources.isEmpty()) {
                return;
            }

            List<BlockPos> placementSupports = collectReplayPlacementSupports(level, min, size, mutations, context);
            if (placementSupports.isEmpty()) {
                return;
            }

            double years = Math.max(1.0, representedYears);
            double age = (Math.log10(years) - 3.0) / 9.0;
            if (age < 0.0) {
                age = 0.0;
            } else if (age > 1.0) {
                age = 1.0;
            }

            double contextScale = 1.0;
            if (context.equals("vanilla_snowfield")) {
                contextScale = 0.45;
            } else if (context.equals("vanilla_mansion")) {
                contextScale = 0.28;
            } else if (context.equals("vanilla_outpost")) {
                contextScale = 0.65;
            }

            double movableDensity = Math.min(1.0, movableSources.size() / (double)Math.max(1, size.getX() * size.getZ()));
            int targetMoves = (int)Math.round((18.0 + age * 220.0) * contextScale * (0.30 + movableDensity * 0.95));
            targetMoves = Math.max(0, Math.min(targetMoves, Math.min(360, movableSources.size() * 2)));

            for (int i = 0; i < targetMoves; i++) {
                boolean importOnly = rng.nextInt(100) < 22;
                BlockState carried;
                if (importOnly) {
                    carried = weightedLocalEndermanCarryBlock(level, min, size, mutations, rng);
                } else {
                    BlockPos source = movableSources.get(rng.nextInt(movableSources.size()));
                    BlockState sourceState = currentBlockState(level, mutations, source);
                    if (!isEndermanTerrainBlock(sourceState) || !currentBlockState(level, mutations, source.above()).isAir()) {
                        continue;
                    }
                    carried = sourceState;
                    mutations.set(source, Blocks.AIR.defaultBlockState());
                }

                BlockPos support = placementSupports.get(rng.nextInt(placementSupports.size()));
                BlockPos target = support.above();
                if (!canPlaceEndermanBlock(level, min, size, mutations, target)) {
                    continue;
                }
                mutations.set(target, carried);
            }
        }

        private List<BlockPos> collectExposedMovableTerrain(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            String context
        ) {
            List<BlockPos> result = new ArrayList<>();
            int inset = context.equals("vanilla_mansion") ? 6 : 3;
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            for (int z = inset; z < size.getZ() - inset; z++) {
                for (int x = inset; x < size.getX() - inset; x++) {
                    int wx = min.getX() + x;
                    int wz = min.getZ() + z;
                    BlockPos top = topSolidOrPlaced(
                        level,
                        min,
                        size,
                        mutations,
                        wx,
                        wz,
                        min.getY(),
                        min.getY() + size.getY() - 2
                    );
                    if (top == null) {
                        continue;
                    }
                    pos.set(top);
                    BlockState state = currentBlockState(level, mutations, pos);
                    if (!isEndermanTerrainBlock(state) || !currentBlockState(level, mutations, pos.above()).isAir()) {
                        continue;
                    }
                    if (context.equals("vanilla_mansion") && hasNearbyStructureBlock(level, mutations, pos, 4)) {
                        continue;
                    }
                    result.add(pos.immutable());
                }
            }
            return result;
        }

        private List<BlockPos> collectReplayPlacementSupports(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            String context
        ) {
            List<BlockPos> result = new ArrayList<>();
            int inset = context.equals("vanilla_mansion") ? 8 : 3;
            for (int z = inset; z < size.getZ() - inset; z++) {
                for (int x = inset; x < size.getX() - inset; x++) {
                    int wx = min.getX() + x;
                    int wz = min.getZ() + z;
                    BlockPos support = topSolidOrPlaced(
                        level,
                        min,
                        size,
                        mutations,
                        wx,
                        wz,
                        min.getY(),
                        min.getY() + size.getY() - 3
                    );
                    if (support == null) {
                        continue;
                    }
                    if (context.equals("vanilla_mansion") && hasNearbyStructureBlock(level, mutations, support, 4)) {
                        continue;
                    }
                    if (canPlaceEndermanBlock(level, min, size, mutations, support.above())) {
                        result.add(support.immutable());
                    }
                }
            }
            return result;
        }

        private BlockState weightedLocalEndermanCarryBlock(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng
        ) {
            Map<Block, Integer> counts = new HashMap<>();
            BlockPos.MutableBlockPos pos = new BlockPos.MutableBlockPos();
            for (int z = 0; z < size.getZ(); z += 2) {
                for (int x = 0; x < size.getX(); x += 2) {
                    int wx = min.getX() + x;
                    int wz = min.getZ() + z;
                    int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, wx, wz) - 1;
                    pos.set(wx, y, wz);
                    if (!inside(min, size, pos)) {
                        continue;
                    }
                    BlockState state = currentBlockState(level, mutations, pos);
                    if (isEndermanTerrainBlock(state)) {
                        counts.merge(state.getBlock(), 1, Integer::sum);
                    }
                }
            }
            int total = 0;
            for (int value : counts.values()) {
                total += value;
            }
            if (total <= 0) {
                return weightedEndermanCarryBlock(rng);
            }
            int roll = rng.nextInt(total);
            for (Map.Entry<Block, Integer> entry : counts.entrySet()) {
                roll -= entry.getValue();
                if (roll < 0) {
                    return entry.getKey().defaultBlockState();
                }
            }
            return weightedEndermanCarryBlock(rng);
        }

        private static boolean hasNearbyStructureBlock(ServerLevel level, Mutations mutations, BlockPos center, int radius) {
            for (BlockPos scan : BlockPos.betweenClosed(center.offset(-radius, -2, -radius), center.offset(radius, 4, radius))) {
                BlockState state = currentBlockState(level, mutations, scan);
                if (isReplayStructureBlock(state)) {
                    return true;
                }
            }
            return false;
        }

        private static boolean isReplayStructureBlock(BlockState state) {
            return state.is(Blocks.DARK_OAK_PLANKS)
                || state.is(Blocks.DARK_OAK_LOG)
                || state.is(Blocks.DARK_OAK_WOOD)
                || state.is(Blocks.DARK_OAK_STAIRS)
                || state.is(Blocks.DARK_OAK_FENCE)
                || state.is(Blocks.DARK_OAK_SLAB)
                || state.is(Blocks.BIRCH_PLANKS)
                || state.is(Blocks.COBBLESTONE)
                || state.is(Blocks.MOSSY_COBBLESTONE)
                || state.is(Blocks.GLASS_PANE)
                || state.is(Blocks.TORCH)
                || state.is(Blocks.CHEST)
                || state.is(Blocks.TNT)
                || state.is(Blocks.HAY_BLOCK)
                || state.is(Blocks.OAK_FENCE);
        }

        private void softenEndermanPlacementProfile(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            List<BlockPos> protectedPillars,
            int maxMoves
        ) {
            BlockPos podiumOrigin = findEndPodiumOrigin(level, min, size);
            relocateUnsupportedEndermanTerrain(level, min, size, mutations, rng, podiumOrigin);

            List<BlockPos> candidateColumns = new ArrayList<>();
            int maxY = min.getY() + size.getY() - 2;
            int workMinX = Math.max(min.getX() + 2, END_PROFILE_MIN_XZ);
            int workMaxX = Math.min(min.getX() + size.getX() - 3, END_PROFILE_MAX_XZ);
            int workMinZ = Math.max(min.getZ() + 2, END_PROFILE_MIN_XZ);
            int workMaxZ = Math.min(min.getZ() + size.getZ() - 3, END_PROFILE_MAX_XZ);
            for (int z = workMinZ; z <= workMaxZ; z++) {
                for (int x = workMinX; x <= workMaxX; x++) {
                    if (isProtectedEndProfileColumn(x, z, protectedPillars)) {
                        continue;
                    }
                    BlockPos top = topGroundedEndermanSurface(level, min, size, mutations, podiumOrigin, x, z, maxY);
                    BlockState placed = top == null ? null : mutations.blocks.get(top);
                    if (placed != null && isEndermanTerrainBlock(placed)) {
                        candidateColumns.add(new BlockPos(x, 0, z));
                    }
                }
            }

            int moved = 0;
            int attempts = Math.max(maxMoves * 18, candidateColumns.size());
            for (int attempt = 0; attempt < attempts && moved < maxMoves && !candidateColumns.isEmpty(); attempt++) {
                BlockPos column = candidateColumns.get(rng.nextInt(candidateColumns.size()));
                BlockPos source = topGroundedEndermanSurface(
                    level,
                    min,
                    size,
                    mutations,
                    podiumOrigin,
                    column.getX(),
                    column.getZ(),
                    maxY
                );
                if (source == null || isProtectedEndProfileColumn(source.getX(), source.getZ(), protectedPillars)) {
                    continue;
                }
                BlockState sourceState = mutations.blocks.get(source);
                if (sourceState == null || !isEndermanTerrainBlock(sourceState)) {
                    continue;
                }

                int neighborHeightSum = 0;
                int neighborCount = 0;
                for (int dz = -1; dz <= 1; dz++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if ((dx == 0 && dz == 0) || (dx != 0 && dz != 0)) {
                            continue;
                        }
                        BlockPos neighbor = topGroundedEndermanSurface(
                            level,
                            min,
                            size,
                            mutations,
                            podiumOrigin,
                            source.getX() + dx,
                            source.getZ() + dz,
                            maxY
                        );
                        if (neighbor != null) {
                            neighborHeightSum += neighbor.getY();
                            neighborCount++;
                        }
                    }
                }
                int excess = source.getY() * neighborCount - neighborHeightSum;
                if (neighborCount < 4 || excess * 2 < 5 * neighborCount) {
                    continue;
                }

                BlockPos destination = null;
                int destinationScore = Integer.MAX_VALUE;
                for (int choice = 0; choice < 18; choice++) {
                    int radius = 1 + rng.nextInt(5);
                    int dx = rng.nextInt(radius * 2 + 1) - radius;
                    int dz = rng.nextInt(radius * 2 + 1) - radius;
                    if ((dx == 0 && dz == 0)
                        || isProtectedEndProfileColumn(source.getX() + dx, source.getZ() + dz, protectedPillars)) {
                        continue;
                    }
                    BlockPos support = topGroundedEndermanSurface(
                        level,
                        min,
                        size,
                        mutations,
                        podiumOrigin,
                        source.getX() + dx,
                        source.getZ() + dz,
                        maxY
                    );
                    if (support == null || source.getY() - support.getY() < 2) {
                        continue;
                    }
                    BlockPos target = support.above();
                    if (!canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                        continue;
                    }
                    int score = support.getY() * 8 + Math.abs(dx) + Math.abs(dz) + rng.nextInt(11);
                    if (score < destinationScore) {
                        destinationScore = score;
                        destination = target;
                    }
                }
                if (destination == null) {
                    continue;
                }

                mutations.set(source, Blocks.AIR.defaultBlockState());
                mutations.set(destination, sourceState);
                moved++;
            }
            trimEndermanNeedleColumns(
                level,
                min,
                size,
                mutations,
                rng,
                podiumOrigin,
                protectedPillars,
                maxMoves * 20
            );
            relocateUnsupportedEndermanTerrain(level, min, size, mutations, rng, podiumOrigin);
            relocateUnsupportedEndermanTerrain(level, min, size, mutations, rng, podiumOrigin);
        }

        private void relocateUnsupportedEndermanTerrain(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            @Nullable BlockPos podiumOrigin
        ) {
            List<BlockPos> unsupported = new ArrayList<>();
            int maxY = min.getY() + size.getY() - 2;
            int workMinX = Math.max(min.getX(), END_PROFILE_MIN_XZ);
            int workMaxX = Math.min(min.getX() + size.getX() - 1, END_PROFILE_MAX_XZ);
            int workMinZ = Math.max(min.getZ(), END_PROFILE_MIN_XZ);
            int workMaxZ = Math.min(min.getZ() + size.getZ() - 1, END_PROFILE_MAX_XZ);
            for (int z = workMinZ; z <= workMaxZ; z++) {
                for (int x = workMinX; x <= workMaxX; x++) {
                    boolean grounded = false;
                    for (int y = END_MAIN_SURFACE_MIN_Y; y <= maxY; y++) {
                        BlockPos p = new BlockPos(x, y, z);
                        BlockState state = effectiveEndReplayState(level, mutations, podiumOrigin, p);
                        if (state.isAir()) {
                            grounded = false;
                            continue;
                        }
                        BlockState placed = mutations.blocks.get(p);
                        if (placed != null && isEndermanRelocatableBlock(placed)) {
                            if (!grounded) {
                                unsupported.add(p);
                            }
                        } else {
                            grounded = state.isSolid();
                        }
                    }
                }
            }

            for (BlockPos source : unsupported) {
                BlockState sourceState = mutations.blocks.get(source);
                if (sourceState == null
                    || !isEndermanRelocatableBlock(sourceState)
                    || !effectiveEndReplayState(level, mutations, podiumOrigin, source).is(sourceState.getBlock())) {
                    continue;
                }

                BlockPos destination = null;
                int destinationScore = Integer.MAX_VALUE;
                for (int choice = 0; choice < 28; choice++) {
                    int radius = 2 + rng.nextInt(13);
                    int dx = rng.nextInt(radius * 2 + 1) - radius;
                    int dz = rng.nextInt(radius * 2 + 1) - radius;
                    int x = source.getX() + dx;
                    int z = source.getZ() + dz;
                    if ((dx == 0 && dz == 0) || isResetEndAreaColumn(x, z)) {
                        continue;
                    }
                    BlockPos support = topGroundedEndermanSurface(
                        level,
                        min,
                        size,
                        mutations,
                        podiumOrigin,
                        x,
                        z,
                        min.getY() + size.getY() - 2
                    );
                    if (support == null || support.getY() > source.getY() + 2) {
                        continue;
                    }
                    BlockPos target = support.above();
                    if (!canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                        continue;
                    }
                    int score = support.getY() * 6 + Math.abs(dx) + Math.abs(dz) + rng.nextInt(13);
                    if (score < destinationScore) {
                        destinationScore = score;
                        destination = target;
                    }
                }
                if (destination == null) {
                    for (int choice = 0; choice < 72; choice++) {
                        int x = workMinX + rng.nextInt(Math.max(1, workMaxX - workMinX + 1));
                        int z = workMinZ + rng.nextInt(Math.max(1, workMaxZ - workMinZ + 1));
                        if (isResetEndAreaColumn(x, z)) {
                            continue;
                        }
                        BlockPos support = topGroundedEndermanSurface(
                            level,
                            min,
                            size,
                            mutations,
                            podiumOrigin,
                            x,
                            z,
                            min.getY() + size.getY() - 2
                        );
                        if (support == null) {
                            continue;
                        }
                        BlockPos target = support.above();
                        if (canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                            destination = target;
                            break;
                        }
                    }
                }
                if (destination != null) {
                    mutations.set(source, Blocks.AIR.defaultBlockState());
                    mutations.set(destination, sourceState);
                }
            }
        }

        private void trimEndermanNeedleColumns(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            @Nullable BlockPos podiumOrigin,
            List<BlockPos> protectedPillars,
            int maxMoves
        ) {
            int moved = 0;
            int maxY = min.getY() + size.getY() - 2;
            int workMinX = Math.max(min.getX() + 2, END_PROFILE_MIN_XZ);
            int workMaxX = Math.min(min.getX() + size.getX() - 3, END_PROFILE_MAX_XZ);
            int workMinZ = Math.max(min.getZ() + 2, END_PROFILE_MIN_XZ);
            int workMaxZ = Math.min(min.getZ() + size.getZ() - 3, END_PROFILE_MAX_XZ);
            for (int pass = 0; pass < 5 && moved < maxMoves; pass++) {
                for (int z = workMinZ; z <= workMaxZ && moved < maxMoves; z++) {
                    for (int x = workMinX; x <= workMaxX && moved < maxMoves; x++) {
                        if (isProtectedEndProfileColumn(x, z, protectedPillars)) {
                            continue;
                        }
                        boolean groundedSurface = true;
                        BlockPos source = topGroundedEndermanSurface(level, min, size, mutations, podiumOrigin, x, z, maxY);
                        if (source == null) {
                            source = topSolidOrPlaced(level, min, size, mutations, x, z, END_MAIN_SURFACE_MIN_Y, maxY);
                            groundedSurface = false;
                        }
                        BlockState sourceState = source == null ? null : mutations.blocks.get(source);
                        if (sourceState == null || !isEndermanTerrainBlock(sourceState)) {
                            continue;
                        }

                        int allowedTop;
                        if (groundedSurface) {
                            int[] neighborHeights = new int[24];
                            int neighborCount = 0;
                            for (int dz = -2; dz <= 2; dz++) {
                                for (int dx = -2; dx <= 2; dx++) {
                                    if (dx == 0 && dz == 0) {
                                        continue;
                                    }
                                    BlockPos neighbor = topGroundedEndermanSurface(
                                        level,
                                        min,
                                        size,
                                        mutations,
                                        podiumOrigin,
                                        x + dx,
                                        z + dz,
                                        maxY
                                    );
                                    if (neighbor == null) {
                                        neighbor = topSolidOrPlaced(
                                            level,
                                            min,
                                            size,
                                            mutations,
                                            x + dx,
                                            z + dz,
                                            END_MAIN_SURFACE_MIN_Y,
                                            maxY
                                        );
                                    }
                                    if (neighbor != null) {
                                        neighborHeights[neighborCount++] = neighbor.getY();
                                    }
                                }
                            }
                            if (neighborCount < 3) {
                                continue;
                            }
                            Arrays.sort(neighborHeights, 0, neighborCount);
                            allowedTop = neighborHeights[neighborCount / 2] + 2 + rng.nextInt(2);
                        } else {
                            int carriedDepth = 0;
                            BlockPos scan = source;
                            while (scan.getY() >= END_MAIN_SURFACE_MIN_Y) {
                                BlockState placed = mutations.blocks.get(scan);
                                if (placed == null || !isEndermanTerrainBlock(placed)) {
                                    break;
                                }
                                carriedDepth++;
                                scan = scan.below();
                            }
                            allowedTop = source.getY() - Math.max(0, carriedDepth - (1 + rng.nextInt(2)));
                        }

                        while (source != null && source.getY() > allowedTop && moved < maxMoves) {
                            sourceState = mutations.blocks.get(source);
                            if (sourceState == null || !isEndermanTerrainBlock(sourceState)) {
                                break;
                            }

                            BlockPos destination = null;
                            int destinationScore = Integer.MAX_VALUE;
                            for (int choice = 0; choice < 48; choice++) {
                                int radius = 2 + rng.nextInt(19);
                                int dx = rng.nextInt(radius * 2 + 1) - radius;
                                int dz = rng.nextInt(radius * 2 + 1) - radius;
                                if ((dx == 0 && dz == 0)
                                    || isProtectedEndProfileColumn(x + dx, z + dz, protectedPillars)) {
                                    continue;
                                }
                                BlockPos support = topGroundedEndermanSurface(
                                    level,
                                    min,
                                    size,
                                    mutations,
                                    podiumOrigin,
                                    x + dx,
                                    z + dz,
                                    maxY
                                );
                                if (support == null || support.getY() >= source.getY() - 1) {
                                    continue;
                                }
                                BlockPos target = support.above();
                                if (!canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                                    continue;
                                }
                                int score = support.getY() * 8 + Math.abs(dx) + Math.abs(dz) + rng.nextInt(9);
                                if (score < destinationScore) {
                                    destinationScore = score;
                                    destination = target;
                                }
                            }
                            if (destination == null) {
                                for (int choice = 0; choice < 64; choice++) {
                                    int destinationX = min.getX() + 2 + rng.nextInt(Math.max(1, size.getX() - 4));
                                    int destinationZ = min.getZ() + 2 + rng.nextInt(Math.max(1, size.getZ() - 4));
                                    if (isProtectedEndProfileColumn(destinationX, destinationZ, protectedPillars)) {
                                        continue;
                                    }
                                    BlockPos support = topGroundedEndermanSurface(
                                        level,
                                        min,
                                        size,
                                        mutations,
                                        podiumOrigin,
                                        destinationX,
                                        destinationZ,
                                        maxY
                                    );
                                    if (support == null) {
                                        continue;
                                    }
                                    BlockPos target = support.above();
                                    if (canPlaceReplayEndermanBlock(level, min, size, mutations, podiumOrigin, target)) {
                                        destination = target;
                                        break;
                                    }
                                }
                            }
                            if (destination == null) {
                                break;
                            }
                            mutations.set(source, Blocks.AIR.defaultBlockState());
                            mutations.set(destination, sourceState);
                            moved++;
                            source = groundedSurface
                                ? topGroundedEndermanSurface(level, min, size, mutations, podiumOrigin, x, z, maxY)
                                : topSolidOrPlaced(level, min, size, mutations, x, z, END_MAIN_SURFACE_MIN_Y, maxY);
                        }
                    }
                }
            }
        }

        @Nullable
        private static BlockPos topGroundedEndermanSurface(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            @Nullable BlockPos podiumOrigin,
            int x,
            int z,
            int maxY
        ) {
            BlockPos support = topEndIslandGroundOnly(level, min, size, x, z, min.getY() + 2, maxY);
            if (support == null || isResetEndAreaColumn(x, z)) {
                return null;
            }
            int top = Math.min(maxY, min.getY() + size.getY() - 2);
            for (int y = support.getY() + 1; y <= top; y++) {
                BlockPos p = new BlockPos(x, y, z);
                BlockState state = effectiveEndReplayState(level, mutations, podiumOrigin, p);
                if (state.isAir()) {
                    return support;
                }
                BlockState placed = mutations.blocks.get(p);
                if (placed == null || !isEndermanTerrainBlock(placed)) {
                    return null;
                }
                support = p;
            }
            return support;
        }

        private static boolean canPlaceReplayEndermanBlock(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            @Nullable BlockPos podiumOrigin,
            BlockPos p
        ) {
            if (!inside(min, size, p)
                || isResetEndAreaColumn(p.getX(), p.getZ())
                || !effectiveEndReplayState(level, mutations, podiumOrigin, p).isAir()) {
                return false;
            }
            BlockState below = effectiveEndReplayState(level, mutations, podiumOrigin, p.below());
            return !below.isAir()
                && !below.is(Blocks.BEDROCK)
                && below.isCollisionShapeFullBlock(level, p.below());
        }

        private static BlockState effectiveEndReplayState(
            ServerLevel level,
            Mutations mutations,
            @Nullable BlockPos podiumOrigin,
            BlockPos p
        ) {
            BlockState state = currentBlockState(level, mutations, p);
            BlockState podiumState = podiumOrigin == null ? null : inactiveEndPodiumState(podiumOrigin, p);
            if (podiumState != null) {
                state = podiumState;
            }
            BlockState spawnState = endSpawnPlatformState(p);
            return spawnState == null ? state : spawnState;
        }

        private static boolean isProtectedEndProfileColumn(int x, int z, List<BlockPos> protectedPillars) {
            for (BlockPos protectedPillar : protectedPillars) {
                int pillarDx = x - protectedPillar.getX();
                int pillarDz = z - protectedPillar.getZ();
                if (pillarDx * pillarDx + pillarDz * pillarDz < 2 * 2) {
                    return true;
                }
            }
            return isResetEndAreaColumn(x, z);
        }

        private static boolean isResetEndAreaColumn(int x, int z) {
            int spawnDx = x - END_SPAWN_PLATFORM_ORIGIN.getX();
            int spawnDz = z - END_SPAWN_PLATFORM_ORIGIN.getZ();
            return Math.abs(spawnDx) <= 2 && Math.abs(spawnDz) <= 2;
        }

        private static boolean isEndermanRelocatableBlock(BlockState state) {
            return isEndermanTerrainBlock(state) || state.is(Blocks.TNT);
        }

        private static boolean isEndermanTerrainBlock(BlockState state) {
            return state.is(Blocks.DIRT)
                || state.is(Blocks.GRASS_BLOCK)
                || state.is(Blocks.GRAVEL)
                || state.is(Blocks.SAND)
                || state.is(Blocks.COARSE_DIRT)
                || state.is(Blocks.ROOTED_DIRT)
                || state.is(Blocks.RED_SAND)
                || state.is(Blocks.MELON)
                || state.is(Blocks.PUMPKIN)
                || state.is(Blocks.CARVED_PUMPKIN)
                || state.is(Blocks.CLAY)
                || state.is(Blocks.MUD);
        }

        private static BlockState currentBlockState(ServerLevel level, Mutations mutations, BlockPos pos) {
            BlockState mutated = mutations.blocks.get(pos);
            return mutated == null ? level.getBlockState(pos) : mutated;
        }

        private static BlockPos topSolidOrPlaced(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            int x,
            int z,
            int minY,
            int maxY
        ) {
            if (x < min.getX() || x >= min.getX() + size.getX() || z < min.getZ() || z >= min.getZ() + size.getZ()) {
                return null;
            }
            int top = Math.min(maxY, min.getY() + size.getY() - 2);
            int bottom = Math.max(minY, min.getY());
            for (int y = top; y >= bottom; y--) {
                BlockPos p = new BlockPos(x, y, z);
                BlockState state = currentBlockState(level, mutations, p);
                BlockState above = currentBlockState(level, mutations, p.above());
                if (!state.isAir() && state.isSolid() && above.isAir()) {
                    return p;
                }
            }
            return null;
        }

        private static BlockPos topEndIslandGroundOrPlaced(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            int x,
            int z,
            int minY,
            int maxY
        ) {
            if (x < min.getX() || x >= min.getX() + size.getX() || z < min.getZ() || z >= min.getZ() + size.getZ()) {
                return null;
            }
            int top = Math.min(maxY, min.getY() + size.getY() - 2);
            int bottom = Math.max(minY, min.getY());
            BlockPos fallbackPlaced = null;
            for (int y = top; y >= bottom; y--) {
                BlockPos p = new BlockPos(x, y, z);
                BlockState state = currentBlockState(level, mutations, p);
                BlockState above = currentBlockState(level, mutations, p.above());
                if (!state.isAir() && state.isSolid() && above.isAir()) {
                    if (state.is(Blocks.END_STONE)) {
                        return p;
                    }
                    if (mutations.blocks.containsKey(p) && fallbackPlaced == null) {
                        fallbackPlaced = p;
                    }
                }
            }
            return fallbackPlaced;
        }

        private static BlockPos topEndIslandGroundOnly(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            int x,
            int z,
            int minY,
            int maxY
        ) {
            if (x < min.getX() || x >= min.getX() + size.getX() || z < min.getZ() || z >= min.getZ() + size.getZ()) {
                return null;
            }
            int top = Math.min(maxY, min.getY() + size.getY() - 2);
            int bottom = Math.max(minY, min.getY());
            long key = BlockPos.asLong(x, 0, z);
            Integer cachedY = END_GROUND_Y_CACHE.get(key);
            if (cachedY == null) {
                cachedY = Integer.MIN_VALUE;
                int cacheTop = min.getY() + size.getY() - 2;
                for (int y = cacheTop; y >= min.getY(); y--) {
                    BlockPos p = new BlockPos(x, y, z);
                    BlockState state = level.getBlockState(p);
                    BlockState above = level.getBlockState(p.above());
                    if (state.is(Blocks.END_STONE) && state.isSolid() && above.isAir()) {
                        cachedY = y;
                        break;
                    }
                }
                END_GROUND_Y_CACHE.put(key, cachedY);
            }
            if (cachedY >= bottom && cachedY <= top) {
                return new BlockPos(x, cachedY, z);
            }
            return null;
        }

        private static boolean canPlaceEndermanBlock(ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, BlockPos p) {
            if (!inside(min, size, p) || !currentBlockState(level, mutations, p).isAir()) {
                return false;
            }
            BlockState below = currentBlockState(level, mutations, p.below());
            return !below.isAir()
                && !below.is(Blocks.BEDROCK)
                && below.isCollisionShapeFullBlock(level, p.below());
        }

        private void applyExplosion(ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, BlockPos center, double radius, boolean chain) {
            Rng rng = new Rng(this.options.seed ^ center.asLong() ^ (chain ? 0xB1A57L : 0xC2EE9L));
            int r = (int)Math.ceil(radius);
            for (BlockPos p : BlockPos.betweenClosed(center.offset(-r, -r, -r), center.offset(r, r, r))) {
                if (!inside(min, size, p)) {
                    continue;
                }
                double dist = Math.sqrt(p.distSqr(center));
                double edgeNoise = (rng.nextDouble() - 0.5) * 1.6;
                if (dist + edgeNoise <= radius && isExplosionBreakable(level.getBlockState(p), mutations.getGlobal(level, min, p))) {
                    mutations.set(p, Blocks.AIR.defaultBlockState());
                }
            }
            if (chain) {
                BlockPos secondary = center.offset(5, 1, -3);
                for (BlockPos p : BlockPos.betweenClosed(secondary.offset(-4, -4, -4), secondary.offset(4, 4, 4))) {
                    if (inside(min, size, p) && Math.sqrt(p.distSqr(secondary)) <= 4.5 && isExplosionBreakable(level.getBlockState(p), mutations.getGlobal(level, min, p))) {
                        mutations.set(p, Blocks.AIR.defaultBlockState());
                    }
                }
            }
        }

        private void applyCompletedStrongholdPortalRoute(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos portalish
        ) {
            applyStrongholdPortalRouteStage(level, min, size, mutations, portalish, 3);
        }

        private void applyStrongholdPortalRouteStage(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos portalish,
            int stage
        ) {
            Rng rng = new Rng(this.options.seed ^ portalish.asLong() ^ 0x57006A7EL);
            BlockPos portalCenter = findPortalFrameClusterCenter(level, min, size, portalish);
            BlockPos target = portalCenter.above(2);
            NaturalRoutePlan naturalPlan = findZeroOrOneBlastNaturalRoute(level, min, size, target);
            if (naturalPlan == null) {
                naturalPlan = findUsefulDoorBlastRoute(level, min, size, target);
            }
            if (naturalPlan == null) {
                naturalPlan = findSequentialReachableDoorBlastRoute(level, min, size, target, 6);
            }
            List<BlockPos> route = naturalPlan == null ? List.of() : naturalPlan.route;
            List<BlockPos> breachCenters = naturalPlan == null ? List.of() : naturalPlan.breaches;
            int visibleBreaches = Math.min(breachCenters.size(),
                Math.max(stage >= 3 ? breachCenters.size() : 0,
                         (breachCenters.size() * stage + 2) / 3));
            for (int i = 0; i < visibleBreaches; i++) {
                BlockPos center = breachCenters.get(i);
                mutations.routeBlastCenters.add(center.immutable());
                mutations.routeUsefulBlastCenters.add(center.immutable());
                carveRouteBlastPocket(level, min, size, mutations, center,
                    2.9, routeBlastRng(center));
                settleExposedRouteFluids(level, min, size, mutations, center, 11);
            }

            List<BlockPos> accessibleSites = findAccessibleRouteBlastSites(level, mutations, route);
            int undergroundMisses = stage * 2;
            int acceptedUndergroundMisses = 0;
            for (int attempt = 0; attempt < undergroundMisses * 8
                && acceptedUndergroundMisses < undergroundMisses
                && !accessibleSites.isEmpty(); attempt++) {
                BlockPos miss = accessibleSites.get(rng.nextInt(accessibleSites.size()));
                Mutations trial = copyMutations(mutations, "underground route miss trial");
                carveRouteBlastPocket(level, min, size, trial, miss,
                    1.8 + rng.nextDouble() * 0.55, rng);
                settleExposedRouteFluids(level, min, size, trial, miss, 9);
                if (!routeMutationPreservesPortalAccess(level, min, size, trial, target)) {
                    continue;
                }
                mutations.blocks.clear();
                mutations.blocks.putAll(trial.blocks);
                mutations.routeBlastCenters.add(miss.immutable());
                mutations.routeUndergroundMissCenters.add(miss.immutable());
                acceptedUndergroundMisses++;
            }

            int surfaceMisses = (stage + 1) / 2;
            BlockPos surfaceAnchor = route.isEmpty() ? target : route.get(route.size() - 1);
            for (int i = 0; i < surfaceMisses; i++) {
                BlockPos miss = findSurfaceBlastSite(level, min, size, surfaceAnchor, rng);
                if (miss != null) {
                    Mutations trial = copyMutations(mutations, "surface route miss trial");
                    carveRouteBlastPocket(level, min, size, trial, miss,
                        1.9 + rng.nextDouble() * 0.55, rng);
                    settleExposedRouteFluids(level, min, size, trial, miss, 9);
                    if (!routeMutationPreservesPortalAccess(level, min, size, trial, target)) {
                        continue;
                    }
                    mutations.blocks.clear();
                    mutations.blocks.putAll(trial.blocks);
                    mutations.routeBlastCenters.add(miss.immutable());
                    mutations.routeSurfaceMissCenters.add(miss.immutable());
                }
            }
            if (stage >= 3) {
                System.out.println("Stronghold route terrain analysis: " + route.size()
                    + " path blocks, " + breachCenters.size()
                    + " blast bottleneck(s) from generated caves/corridors to surface");
                System.out.println("Stronghold route blast centers: " + mutations.routeBlastCenters);
            }
        }

        private boolean routeMutationPreservesPortalAccess(
            ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, BlockPos portalTarget
        ) {
            BlockPos portalStart = findNearbyStandablePosition(
                level, min, size, portalTarget, 4);
            if (portalStart == null) {
                return false;
            }
            ReachableMobSpace surface = floodSurfaceReachability(
                level, min, size, mutations, 700000);
            return nearestPortalRoomApproach(surface.positions, portalStart, 36L, 2) != null;
        }

        private record RouteSearchNode(BlockPos pos, int cost, int priority) implements Comparable<RouteSearchNode> {
            @Override
            public int compareTo(RouteSearchNode other) {
                return Integer.compare(this.priority, other.priority);
            }
        }

    private record NaturalRoutePlan(List<BlockPos> route, List<BlockPos> breaches) {}

    private record ReachableMobSpace(
        Set<Long> positions,
        Map<Long, Long> parents,
        Map<Long, Integer> distances
    ) {}

    private record FluidFlowNode(BlockPos pos, Block fluidBlock, int horizontalBudget) {}

        private NaturalRoutePlan findZeroOrOneBlastNaturalRoute(
            ServerLevel level, BlockPos min, Vec3i size, BlockPos portalTarget
        ) {
        /* Keep the goal in the portal room. A wider nearest-air search can select a
         * corridor on the opposite side of a wall and prove the wrong route. */
        BlockPos portalStart = findNearbyStandablePosition(level, min, size, portalTarget, 4);
            if (portalStart == null) {
                return null;
            }
            ReachableMobSpace portalSpace = floodMobReachability(
                level, min, size, List.of(portalStart), 350000, true);

            List<BlockPos> surfaceStarts = new ArrayList<>();
            for (int z = min.getZ() + 2; z < min.getZ() + size.getZ() - 2; z += 2) {
                for (int x = min.getX() + 2; x < min.getX() + size.getX() - 2; x += 2) {
                    int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z);
                    BlockPos p = new BlockPos(x, y, z);
                    if (inside(min, size, p) && isWalkableEncounterSite(level, null, p)) {
                        surfaceStarts.add(p);
                    }
                }
            }
            ReachableMobSpace surfaceSpace = floodMobReachability(
                level, min, size, surfaceStarts, 700000, false);

        BlockPos zeroMeeting = null;
        int zeroScore = Integer.MAX_VALUE;
        for (long key : portalSpace.positions) {
            if (surfaceSpace.positions.contains(key)) {
                int score = portalSpace.distances.getOrDefault(key, Integer.MAX_VALUE / 2)
                    + surfaceSpace.distances.getOrDefault(key, Integer.MAX_VALUE / 2);
                if (score < zeroScore) {
                    zeroScore = score;
                    zeroMeeting = BlockPos.of(key);
                }
            }
        }

            BlockPos portalSide = null;
            BlockPos surfaceSide = null;
            BlockPos blastCenter = null;
        int bestScore = Integer.MAX_VALUE;
        final int blastCostInSteps = 24;
        for (long key : portalSpace.positions) {
            BlockPos a = BlockPos.of(key);
                for (int dy = -4; dy <= 4; dy++) {
                    for (int dz = -5; dz <= 5; dz++) {
                        for (int dx = -5; dx <= 5; dx++) {
                            double distance = Math.sqrt(dx * dx + dy * dy + dz * dz);
                            if (distance < 2.0 || distance > 6.0) {
                                continue;
                            }
                            BlockPos b = a.offset(dx, dy, dz);
                            if (!surfaceSpace.positions.contains(b.asLong())) {
                                continue;
                            }
                            int score = portalSpace.distances.getOrDefault(key, Integer.MAX_VALUE / 2)
                                + surfaceSpace.distances.getOrDefault(b.asLong(), Integer.MAX_VALUE / 2)
                                + blastCostInSteps;
                            if (score >= bestScore) {
                                continue;
                            }
                            BlockPos center = pointOnLine(a, b, 0.5);
                            if (blastCanJoin(level, a, b, center, 2.9)
                                && blastCreatesTraversableBridge(level, min, size, b, a, center)) {
                                portalSide = a;
                                surfaceSide = b;
                                blastCenter = center;
                                bestScore = score;
                            }
                        }
                }
            }
        }
        System.out.println("Stronghold route candidates: zero-blast score "
            + (zeroMeeting == null ? "none" : zeroScore)
            + ", one-blast score " + (blastCenter == null ? "none" : bestScore)
            + ", one-blast center " + blastCenter);
        if (zeroMeeting != null && (blastCenter == null || zeroScore <= bestScore)) {
            return new NaturalRoutePlan(
                joinReachabilityPaths(portalStart, zeroMeeting, portalSpace.parents,
                                      zeroMeeting, surfaceSpace.parents),
                List.of());
        }
        if (blastCenter == null) {
            return null;
            }
        return new NaturalRoutePlan(
            joinReachabilityPaths(portalStart, portalSide, portalSpace.parents,
                                  surfaceSide, surfaceSpace.parents),
            List.of(blastCenter));
    }

    private NaturalRoutePlan findUsefulDoorBlastRoute(
        ServerLevel level, BlockPos min, Vec3i size, BlockPos portalTarget
    ) {
        BlockPos portalStart = findNearbyStandablePosition(level, min, size, portalTarget, 4);
        if (portalStart == null) {
            return null;
        }
        ReachableMobSpace portalSpace = floodMobReachability(
            level, min, size, List.of(portalStart), 350000, true);
        List<BlockPos> doors = new ArrayList<>();
        int radius = 96;
        int minX = Math.max(min.getX(), portalTarget.getX() - radius);
        int maxX = Math.min(min.getX() + size.getX() - 1, portalTarget.getX() + radius);
        int minY = Math.max(min.getY(), portalTarget.getY() - 48);
        int maxY = Math.min(min.getY() + size.getY() - 1, portalTarget.getY() + 64);
        int minZ = Math.max(min.getZ(), portalTarget.getZ() - radius);
        int maxZ = Math.min(min.getZ() + size.getZ() - 1, portalTarget.getZ() + radius);
        for (BlockPos p : BlockPos.betweenClosed(minX, minY, minZ, maxX, maxY, maxZ)) {
            if (level.getBlockState(p).getBlock() instanceof DoorBlock) {
                doors.add(p.immutable());
            }
        }
        doors.sort((a, b) -> Long.compare(
            routeProgressDistance(a, portalStart), routeProgressDistance(b, portalStart)));
        Set<Long> tested = new HashSet<>();
        for (BlockPos door : doors) {
            BlockPos center = door;
            long columnKey = BlockPos.asLong(center.getX(), 0, center.getZ());
            if (!tested.add(columnKey) || !isNearReachableSpace(center, portalSpace.positions, 5)) {
                continue;
            }
            Mutations trial = new Mutations("stronghold door breach trial");
            carveRouteBlastPocket(level, min, size, trial, center, 2.9, routeBlastRng(center));
            settleExposedRouteFluids(level, min, size, trial, center, 11);
            List<BlockPos> route = findTraversableRouteFromSurface(
                level, min, size, trial, portalStart, 700000);
            if (!route.isEmpty()) {
                System.out.println("Stronghold exact door breach accepted at " + center
                    + "; traversable route length " + route.size());
                return new NaturalRoutePlan(route, List.of(center));
            }
        }
        System.out.println("Stronghold exact door breach: no reachable door produced a surface route");
        return null;
    }

    private NaturalRoutePlan findSequentialReachableDoorBlastRoute(
        ServerLevel level, BlockPos min, Vec3i size, BlockPos portalTarget, int maxBlasts
    ) {
        BlockPos portalStart = findNearbyStandablePosition(level, min, size, portalTarget, 4);
        if (portalStart == null) {
            return null;
        }
        List<BlockPos> doors = findStrongholdDoors(level, min, size, portalTarget, 112);
        Mutations cumulative = new Mutations("sequential stronghold route trial");
        List<BlockPos> accepted = new ArrayList<>();
        for (int stage = 0; stage <= maxBlasts; stage++) {
            ReachableMobSpace surface = floodSurfaceReachability(
                level, min, size, cumulative, 700000);
            ReachableMobSpace portal = floodMobReachability(
                level, min, size, cumulative, List.of(portalStart), 350000, true);
            BlockPos meeting = nearestReachabilityIntersection(
                surface.positions, portal.positions, portalStart);
            if (meeting != null) {
                List<BlockPos> route = joinReachabilityPaths(
                    portalStart, meeting, portal.parents, meeting, surface.parents);
                System.out.println("Stronghold sequential route accepted with " + accepted.size()
                    + " blast(s), route length " + route.size());
                return new NaturalRoutePlan(route, List.copyOf(accepted));
            }
            BlockPos portalRoomApproach = nearestPortalRoomApproach(
                surface.positions, portalStart, 36L, 2);
            if (portalRoomApproach != null) {
                List<BlockPos> route = traceToAnyRoot(portalRoomApproach, surface.parents);
                Collections.reverse(route);
                System.out.println("Stronghold portal-room approach accepted with "
                    + accepted.size() + " blast(s), route length " + route.size()
                    + ", endpoint " + portalRoomApproach);
                return new NaturalRoutePlan(route, List.copyOf(accepted));
            }
            if (stage == maxBlasts) {
                break;
            }
            long baselineDistance = nearestSquaredDistance(surface.positions, portalStart);
            BlockPos bestDoor = null;
            ReachableMobSpace bestSurface = null;
            long bestDistance = baselineDistance;
            int bestGrowth = 0;
            int tested = 0;
            List<BlockPos> frontier = findReachableBlastFrontier(
                level, min, size, cumulative, surface, portalStart);
            frontier.addAll(doors);
            frontier.sort((a, b) -> Long.compare(
                routeProgressDistance(a, portalStart), routeProgressDistance(b, portalStart)));
            Set<Long> candidateKeys = new HashSet<>();
            for (BlockPos door : frontier) {
                if (accepted.contains(door)
                    || !candidateKeys.add(door.asLong())
                    || !isNearReachableSpace(door, surface.positions, 5)) {
                    continue;
                }
                Mutations trial = copyMutations(cumulative, "sequential door candidate");
                carveRouteBlastPocket(level, min, size, trial, door, 2.9, routeBlastRng(door));
                settleExposedRouteFluids(level, min, size, trial, door, 11);
                ReachableMobSpace expanded = floodSurfaceReachability(
                    level, min, size, trial, 700000);
                int growth = expanded.positions.size() - surface.positions.size();
                long distance = nearestSquaredDistance(expanded.positions, portalStart);
                if (expanded.positions.contains(portalStart.asLong())) {
                    bestDoor = door;
                    bestSurface = expanded;
                    bestDistance = -1;
                    break;
                }
                if (growth > 0 && (distance < bestDistance
                    || (distance == bestDistance && growth > bestGrowth))) {
                    bestDoor = door;
                    bestSurface = expanded;
                    bestDistance = distance;
                    bestGrowth = growth;
                }
                if (++tested >= 48) {
                    break;
                }
            }
            if (bestDoor == null || bestSurface == null) {
                System.out.println("Stronghold sequential route stopped at stage " + stage
                    + ": no reachable door blast improved traversal");
                return null;
            }
            carveRouteBlastPocket(level, min, size, cumulative, bestDoor, 2.9, routeBlastRng(bestDoor));
            settleExposedRouteFluids(level, min, size, cumulative, bestDoor, 11);
            accepted.add(bestDoor.immutable());
            System.out.println("Stronghold sequential route stage " + (stage + 1)
                + " accepted door " + bestDoor + ", reachable growth " + bestGrowth
                + ", nearest portal distance^2 " + bestDistance);
        }
        return null;
    }

    private BlockPos nearestPortalRoomApproach(
        Set<Long> positions, BlockPos target, long maxHorizontalDistanceSquared,
        int maxVerticalDifference
    ) {
        BlockPos best = null;
        long bestDistance = maxHorizontalDistanceSquared + 1;
        for (long key : positions) {
            BlockPos p = BlockPos.of(key);
            long dx = p.getX() - target.getX();
            long dy = p.getY() - target.getY();
            long dz = p.getZ() - target.getZ();
            if (Math.abs(dy) > maxVerticalDifference) {
                continue;
            }
            long distance = dx * dx + dz * dz;
            if (distance < bestDistance) {
                best = p;
                bestDistance = distance;
            }
        }
        return best;
    }

    private BlockPos nearestReachabilityIntersection(
        Set<Long> first, Set<Long> second, BlockPos target
    ) {
        Set<Long> smaller = first.size() <= second.size() ? first : second;
        Set<Long> larger = smaller == first ? second : first;
        BlockPos best = null;
        double bestDistance = Double.POSITIVE_INFINITY;
        for (long key : smaller) {
            if (!larger.contains(key)) {
                continue;
            }
            BlockPos p = BlockPos.of(key);
            double distance = p.distSqr(target);
            if (distance < bestDistance) {
                best = p;
                bestDistance = distance;
            }
        }
        return best;
    }

    private List<BlockPos> findReachableBlastFrontier(
        ServerLevel level, BlockPos min, Vec3i size, Mutations mutations,
        ReachableMobSpace surface, BlockPos target
    ) {
        List<BlockPos> candidates = new ArrayList<>();
        Set<Long> seen = new HashSet<>();
        int radius = 128;
        for (long key : surface.positions) {
            BlockPos feet = BlockPos.of(key);
            if (Math.abs(feet.getX() - target.getX()) > radius
                || Math.abs(feet.getZ() - target.getZ()) > radius) {
                continue;
            }
            int terrainSurface = level.getHeight(
                Heightmap.Types.WORLD_SURFACE, feet.getX(), feet.getZ());
            if (feet.getY() >= terrainSurface - 1) {
                continue;
            }
            for (Direction direction : Direction.values()) {
                BlockPos center = feet.relative(direction);
                if (!inside(min, size, center) || !seen.add(center.asLong())) {
                    continue;
                }
                BlockState state = currentBlockState(level, mutations, center);
                if (!state.getFluidState().isEmpty()
                    || !isExplosionBreakable(level.getBlockState(center), state)) {
                    continue;
                }
                candidates.add(center.immutable());
            }
        }
        return candidates;
    }

    private List<BlockPos> findStrongholdDoors(
        ServerLevel level, BlockPos min, Vec3i size, BlockPos portalTarget, int radius
    ) {
        List<BlockPos> doors = new ArrayList<>();
        Set<Long> columns = new HashSet<>();
        int minX = Math.max(min.getX(), portalTarget.getX() - radius);
        int maxX = Math.min(min.getX() + size.getX() - 1, portalTarget.getX() + radius);
        int minY = Math.max(min.getY(), portalTarget.getY() - 48);
        int maxY = Math.min(min.getY() + size.getY() - 1, portalTarget.getY() + 80);
        int minZ = Math.max(min.getZ(), portalTarget.getZ() - radius);
        int maxZ = Math.min(min.getZ() + size.getZ() - 1, portalTarget.getZ() + radius);
        for (BlockPos p : BlockPos.betweenClosed(minX, minY, minZ, maxX, maxY, maxZ)) {
            if (level.getBlockState(p).getBlock() instanceof DoorBlock) {
                long key = BlockPos.asLong(p.getX(), 0, p.getZ());
                if (columns.add(key)) {
                    doors.add(p.immutable());
                }
            }
        }
        return doors;
    }

    private Mutations copyMutations(Mutations source, String summary) {
        Mutations copy = new Mutations(summary);
        copy.blocks.putAll(source.blocks);
        return copy;
    }

    private long nearestSquaredDistance(Set<Long> positions, BlockPos target) {
        long best = Long.MAX_VALUE;
        for (long key : positions) {
            BlockPos p = BlockPos.of(key);
            long distance = routeProgressDistance(p, target);
            if (distance < best) {
                best = distance;
            }
        }
        return best;
    }

    private long routeProgressDistance(BlockPos p, BlockPos target) {
        long dx = p.getX() - target.getX();
        long dy = p.getY() - target.getY();
        long dz = p.getZ() - target.getZ();
        return dx * dx + dz * dz + 9L * dy * dy;
    }

    private ReachableMobSpace floodSurfaceReachability(
        ServerLevel level, BlockPos min, Vec3i size, Mutations mutations, int limit
    ) {
        List<BlockPos> starts = new ArrayList<>();
        for (int z = min.getZ() + 2; z < min.getZ() + size.getZ() - 2; z += 2) {
            for (int x = min.getX() + 2; x < min.getX() + size.getX() - 2; x += 2) {
                int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z);
                BlockPos start = new BlockPos(x, y, z);
                if (inside(min, size, start) && isWalkableEncounterSite(level, mutations, start)) {
                    starts.add(start);
                }
            }
        }
        return floodMobReachability(level, min, size, mutations, starts, limit, false);
    }

    private boolean isNearReachableSpace(BlockPos center, Set<Long> reachable, int radius) {
        for (BlockPos p : BlockPos.betweenClosed(center.offset(-radius, -radius, -radius),
                                                   center.offset(radius, radius, radius))) {
            if (reachable.contains(p.asLong())) {
                return true;
            }
        }
        return false;
    }

    private List<BlockPos> findTraversableRouteFromSurface(
        ServerLevel level, BlockPos min, Vec3i size, Mutations mutations,
        BlockPos target, int limit
    ) {
        if (!isWalkableEncounterSite(level, mutations, target)) {
            return List.of();
        }
        ArrayDeque<BlockPos> queue = new ArrayDeque<>();
        Set<Long> visited = new HashSet<>();
        Map<Long, Long> parents = new HashMap<>();
        for (int z = min.getZ() + 2; z < min.getZ() + size.getZ() - 2; z += 2) {
            for (int x = min.getX() + 2; x < min.getX() + size.getX() - 2; x += 2) {
                int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z);
                BlockPos start = new BlockPos(x, y, z);
                if (inside(min, size, start)
                    && isWalkableEncounterSite(level, mutations, start)
                    && visited.add(start.asLong())) {
                    queue.addLast(start);
                }
            }
        }
        while (!queue.isEmpty() && visited.size() < limit) {
            BlockPos current = queue.removeFirst();
            if (current.equals(target)) {
                List<BlockPos> route = traceToAnyRoot(target, parents);
                Collections.reverse(route);
                return route;
            }
            for (Direction direction : Direction.Plane.HORIZONTAL) {
                BlockPos next = findMobStepOrFall(level, min, size, mutations, current,
                    direction.getStepX(), direction.getStepZ());
                if (next != null && visited.add(next.asLong())) {
                    parents.put(next.asLong(), current.asLong());
                    queue.addLast(next);
                }
            }
        }
        return List.of();
    }

    private ReachableMobSpace floodMobReachability(
        ServerLevel level, BlockPos min, Vec3i size, List<BlockPos> starts, int limit,
        boolean reverseMovement
    ) {
        return floodMobReachability(level, min, size, null, starts, limit, reverseMovement);
    }

    private ReachableMobSpace floodMobReachability(
        ServerLevel level, BlockPos min, Vec3i size, @Nullable Mutations mutations,
        List<BlockPos> starts, int limit, boolean reverseMovement
    ) {
        Set<Long> visited = new HashSet<>();
        Map<Long, Long> parents = new HashMap<>();
        Map<Long, Integer> distances = new HashMap<>();
        ArrayDeque<BlockPos> queue = new ArrayDeque<>();
        for (BlockPos start : starts) {
            if (isWalkableEncounterSite(level, mutations, start) && visited.add(start.asLong())) {
                queue.add(start);
                distances.put(start.asLong(), 0);
                }
            }
            while (!queue.isEmpty() && visited.size() < limit) {
                BlockPos current = queue.removeFirst();
                for (int dz = -1; dz <= 1; dz++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if ((dx == 0 && dz == 0) || (dx != 0 && dz != 0)) {
                            continue;
                        }
                        if (reverseMovement) {
                            for (int y = current.getY() - 1; y <= current.getY() + 3; y++) {
                                BlockPos predecessor = new BlockPos(current.getX() - dx, y, current.getZ() - dz);
                                if (!inside(min, size, predecessor)
                                    || !isWalkableEncounterSite(level, mutations, predecessor)) {
                                    continue;
                                }
                                BlockPos forward = findMobStepOrFall(
                                    level, min, size, mutations, predecessor, dx, dz);
                                if (current.equals(forward) && visited.add(predecessor.asLong())) {
                                    parents.put(predecessor.asLong(), current.asLong());
                                    distances.put(predecessor.asLong(),
                                        distances.getOrDefault(current.asLong(), 0) + 1);
                                    queue.addLast(predecessor);
                                }
                            }
                        } else {
                            BlockPos next = findMobStepOrFall(
                                level, min, size, mutations, current, dx, dz);
                            if (next != null && visited.add(next.asLong())) {
                                parents.put(next.asLong(), current.asLong());
                                distances.put(next.asLong(),
                                    distances.getOrDefault(current.asLong(), 0) + 1);
                                queue.addLast(next);
                            }
                        }
                    }
                }
            }
        return new ReachableMobSpace(visited, parents, distances);
        }

        private BlockPos findMobStepOrFall(
            ServerLevel level, BlockPos min, Vec3i size, BlockPos from, int dx, int dz
        ) {
            return findMobStepOrFall(level, min, size, null, from, dx, dz);
        }

        private BlockPos findMobStepOrFall(
            ServerLevel level, BlockPos min, Vec3i size, @Nullable Mutations mutations,
            BlockPos from, int dx, int dz
        ) {
            for (int y = from.getY() + 1; y >= from.getY() - 3; y--) {
                BlockPos candidate = new BlockPos(from.getX() + dx, y, from.getZ() + dz);
                if (!inside(min, size, candidate)) {
                    continue;
                }
                if (isWalkableEncounterSite(level, mutations, candidate)) {
                    if (dx != 0 && dz != 0
                        && !hasDiagonalMobClearance(level, mutations, from, candidate, dx, dz)) {
                        continue;
                    }
                    return candidate;
                }
                BlockState state = mutations == null
                    ? level.getBlockState(candidate)
                    : currentBlockState(level, mutations, candidate);
                if (y <= from.getY() && !state.isAir()) {
                    return null;
                }
            }
            return null;
        }

        private boolean hasDiagonalMobClearance(
            ServerLevel level, @Nullable Mutations mutations,
            BlockPos from, BlockPos landing, int dx, int dz
        ) {
            BlockPos sideX = new BlockPos(from.getX() + dx, landing.getY(), from.getZ());
            BlockPos sideZ = new BlockPos(from.getX(), landing.getY(), from.getZ() + dz);
            return hasMobBodyClearance(level, mutations, sideX)
                && hasMobBodyClearance(level, mutations, sideZ);
        }

    private boolean hasMobBodyClearance(
        ServerLevel level, @Nullable Mutations mutations, BlockPos feet
    ) {
            BlockState at = mutations == null
                ? level.getBlockState(feet)
                : currentBlockState(level, mutations, feet);
            BlockState above = mutations == null
                ? level.getBlockState(feet.above())
                : currentBlockState(level, mutations, feet.above());
        return isEmptyMobBodySpace(level, feet, at)
            && isEmptyMobBodySpace(level, feet.above(), above);
    }

    private boolean isEmptyMobBodySpace(ServerLevel level, BlockPos pos, BlockState state) {
        return state.getFluidState().isEmpty()
            && state.getCollisionShape(level, pos).isEmpty();
    }

        private BlockPos findNearbyStandablePosition(
            ServerLevel level, BlockPos min, Vec3i size, BlockPos origin, int radius
        ) {
            BlockPos best = null;
            double bestDistance = Double.POSITIVE_INFINITY;
            for (BlockPos p : BlockPos.betweenClosed(origin.offset(-radius, -radius, -radius),
                                                       origin.offset(radius, radius, radius))) {
                if (inside(min, size, p) && isWalkableEncounterSite(level, null, p)) {
                    double distance = p.distSqr(origin);
                    if (distance < bestDistance) {
                        best = p.immutable();
                        bestDistance = distance;
                    }
                }
            }
            return best;
        }

        private boolean blastCanJoin(
            ServerLevel level, BlockPos from, BlockPos to, BlockPos center, double radius
        ) {
            boolean foundSolid = false;
            int samples = Math.max(2, (int)Math.ceil(Math.sqrt(from.distSqr(to)) * 2.0));
            for (int i = 1; i < samples; i++) {
                BlockPos p = pointOnLine(from, to, (double)i / samples);
                BlockState state = level.getBlockState(p);
                if (!state.isAir()) {
                    if (!isExplosionBreakable(state, state) || Math.sqrt(p.distSqr(center)) > radius) {
                        return false;
                    }
                    foundSolid = true;
                }
            }
            return foundSolid;
        }

        private Rng routeBlastRng(BlockPos center) {
            return new Rng(this.options.seed ^ center.asLong() ^ 0xB1A57B1A57L);
        }

        private boolean blastCreatesTraversableBridge(
            ServerLevel level, BlockPos min, Vec3i size,
            BlockPos surfaceSide, BlockPos portalSide, BlockPos center
        ) {
            Mutations trial = new Mutations("route bridge trial");
            carveRouteBlastPocket(level, min, size, trial, center, 2.9, routeBlastRng(center));
            settleExposedRouteFluids(level, min, size, trial, center, 11);
            ArrayDeque<BlockPos> queue = new ArrayDeque<>();
            Set<Long> visited = new HashSet<>();
            queue.add(surfaceSide);
            visited.add(surfaceSide.asLong());
            int limit = 5000;
            while (!queue.isEmpty() && visited.size() < limit) {
                BlockPos current = queue.removeFirst();
                if (current.equals(portalSide)) {
                    return true;
                }
                for (int dz = -1; dz <= 1; dz++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        if (dx == 0 && dz == 0) {
                            continue;
                        }
                        BlockPos next = findMobStepOrFall(level, min, size, trial, current, dx, dz);
                        if (next != null && next.distSqr(center) <= 100.0 && visited.add(next.asLong())) {
                            queue.addLast(next);
                        }
                    }
                }
            }
            return false;
        }

        private List<BlockPos> joinReachabilityPaths(
            BlockPos portalStart, BlockPos portalMeeting, Map<Long, Long> portalParents,
            BlockPos surfaceMeeting, Map<Long, Long> surfaceParents
        ) {
            List<BlockPos> route = traceToAnyRoot(portalMeeting, portalParents);
            Collections.reverse(route);
            List<BlockPos> surfacePath = traceToAnyRoot(surfaceMeeting, surfaceParents);
            if (!surfaceMeeting.equals(portalMeeting)) {
                route.add(surfaceMeeting);
            }
            route.addAll(surfacePath.subList(Math.min(1, surfacePath.size()), surfacePath.size()));
            return route;
        }

        private List<BlockPos> traceParentPath(BlockPos root, BlockPos end, Map<Long, Long> parents) {
            List<BlockPos> reversed = new ArrayList<>();
            long key = end.asLong();
            reversed.add(end);
            while (key != root.asLong()) {
                Long parent = parents.get(key);
                if (parent == null) {
                    break;
                }
                key = parent;
                reversed.add(BlockPos.of(key));
            }
            Collections.reverse(reversed);
            return reversed;
        }

        private List<BlockPos> traceToAnyRoot(BlockPos start, Map<Long, Long> parents) {
            List<BlockPos> path = new ArrayList<>();
            long key = start.asLong();
            path.add(start);
            while (parents.containsKey(key)) {
                key = parents.get(key);
                path.add(BlockPos.of(key));
            }
            return path;
        }

        private List<BlockPos> findLeastDestructiveStrongholdRoute(
            ServerLevel level, BlockPos min, Vec3i size, BlockPos start
        ) {
            PriorityQueue<RouteSearchNode> open = new PriorityQueue<>();
            Map<Long, Integer> costs = new HashMap<>();
            Map<Long, Long> parents = new HashMap<>();
            long startKey = start.asLong();
            costs.put(startKey, 0);
            open.add(new RouteSearchNode(start, 0, routeSurfaceHeuristic(level, start)));

            BlockPos goal = null;
            int visited = 0;
            int visitLimit = 750000;
            while (!open.isEmpty() && visited++ < visitLimit) {
                RouteSearchNode current = open.poll();
                long currentKey = current.pos.asLong();
                if (current.cost != costs.getOrDefault(currentKey, Integer.MAX_VALUE)) {
                    continue;
                }
                BlockState currentState = level.getBlockState(current.pos);
                if (currentState.isAir() && level.canSeeSky(current.pos)) {
                    goal = current.pos;
                    break;
                }
                for (Direction direction : Direction.values()) {
                    BlockPos next = current.pos.relative(direction);
                    if (!inside(min, size, next)) {
                        continue;
                    }
                    BlockState state = level.getBlockState(next);
                    if (!state.isAir() && !isExplosionBreakable(state, state)) {
                        continue;
                    }
                    int step = state.isAir() ? 1 : 900;
                    if (state.getFluidState().isSource()) {
                        step += 300;
                    }
                    int nextCost = current.cost + step;
                    long nextKey = next.asLong();
                    if (nextCost >= costs.getOrDefault(nextKey, Integer.MAX_VALUE)) {
                        continue;
                    }
                    costs.put(nextKey, nextCost);
                    parents.put(nextKey, currentKey);
                    open.add(new RouteSearchNode(next, nextCost,
                        nextCost + routeSurfaceHeuristic(level, next)));
                }
            }

            if (goal == null) {
                return List.of();
            }
            List<BlockPos> reversed = new ArrayList<>();
            long key = goal.asLong();
            while (true) {
                reversed.add(BlockPos.of(key));
                if (key == startKey) {
                    break;
                }
                Long parent = parents.get(key);
                if (parent == null) {
                    return List.of();
                }
                key = parent;
            }
            List<BlockPos> route = new ArrayList<>(reversed.size());
            for (int i = reversed.size() - 1; i >= 0; i--) {
                route.add(reversed.get(i));
            }
            return route;
        }

        private int routeSurfaceHeuristic(ServerLevel level, BlockPos pos) {
            int surface = level.getHeight(Heightmap.Types.WORLD_SURFACE, pos.getX(), pos.getZ());
            return Math.max(0, surface - pos.getY());
        }

        private List<BlockPos> findRouteBreachCenters(ServerLevel level, List<BlockPos> route) {
            List<BlockPos> centers = new ArrayList<>();
            BlockPos last = null;
            for (BlockPos pos : route) {
                if (level.getBlockState(pos).isAir()) {
                    continue;
                }
                if (last == null || pos.distSqr(last) > 7.0) {
                    centers.add(pos);
                    last = pos;
                }
            }
            return centers;
        }

        private List<BlockPos> findAccessibleRouteBlastSites(
            ServerLevel level, Mutations mutations, List<BlockPos> route
        ) {
            List<BlockPos> sites = new ArrayList<>();
            /* Walk backward from the surface and stop at the first unopened wall. */
            for (int i = route.size() - 1; i >= 0; i--) {
                BlockPos pos = route.get(i);
                if (!currentBlockState(level, mutations, pos).isAir()) {
                    break;
                }
                if (isWalkableEncounterSite(level, mutations, pos)) {
                    sites.add(pos);
                }
            }
            return sites;
        }

        private BlockPos findSurfaceBlastSite(
            ServerLevel level, BlockPos min, Vec3i size, BlockPos anchor, Rng rng
        ) {
            for (int attempt = 0; attempt < 48; attempt++) {
                double angle = rng.nextDouble() * Math.PI * 2.0;
                int distance = 12 + rng.nextInt(38);
                int x = anchor.getX() + (int)Math.round(Math.cos(angle) * distance);
                int z = anchor.getZ() + (int)Math.round(Math.sin(angle) * distance);
                int y = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z);
                BlockPos site = new BlockPos(x, y, z);
                if (inside(min, size, site) && level.canSeeSky(site)
                    && isWalkableEncounterSite(level, null, site)) {
                    return site;
                }
            }
            return null;
        }

    private boolean isWalkableEncounterSite(ServerLevel level, @Nullable Mutations mutations, BlockPos pos) {
        BlockState at = mutations == null ? level.getBlockState(pos) : currentBlockState(level, mutations, pos);
        BlockState above = mutations == null ? level.getBlockState(pos.above()) : currentBlockState(level, mutations, pos.above());
        BlockState below = mutations == null ? level.getBlockState(pos.below()) : currentBlockState(level, mutations, pos.below());
        return isEmptyMobBodySpace(level, pos, at)
            && isEmptyMobBodySpace(level, pos.above(), above)
            && below.isFaceSturdy(level, pos.below(), Direction.UP);
    }

        private BlockPos findPortalFrameClusterCenter(ServerLevel level, BlockPos min, Vec3i size, BlockPos portalish) {
            int sx = 0;
            int sy = 0;
            int sz = 0;
            int count = 0;
            for (BlockPos p : BlockPos.betweenClosed(portalish.offset(-8, -4, -8), portalish.offset(8, 4, 8))) {
                if (inside(min, size, p) && level.getBlockState(p).is(Blocks.END_PORTAL_FRAME)) {
                    sx += p.getX();
                    sy += p.getY();
                    sz += p.getZ();
                    count++;
                }
            }
            if (count == 0) {
                return portalish;
            }
            return new BlockPos(Math.round((float)sx / count), Math.round((float)sy / count), Math.round((float)sz / count));
        }

        private BlockPos findStrongholdRouteEntrance(ServerLevel level, BlockPos min, Vec3i size, BlockPos portalCenter, Rng rng) {
            double angle = rng.nextDouble() * Math.PI * 2.0;
            int distance = 46 + rng.nextInt(24);
            int x = portalCenter.getX() + (int)Math.round(Math.cos(angle) * distance);
            int z = portalCenter.getZ() + (int)Math.round(Math.sin(angle) * distance);
            x = Math.max(min.getX() + 12, Math.min(min.getX() + size.getX() - 13, x));
            z = Math.max(min.getZ() + 12, Math.min(min.getZ() + size.getZ() - 13, z));
            int surfaceY = level.getHeight(Heightmap.Types.WORLD_SURFACE, x, z);
            int y = Math.max(portalCenter.getY() + 24, surfaceY - 4);
            y = Math.max(min.getY() + 10, Math.min(min.getY() + size.getY() - 12, y));
            return new BlockPos(x, y, z);
        }

        private void carveBlastedPolyline(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            Rng rng,
            BlockPos from,
            BlockPos to,
            int pockets
        ) {
            for (int i = 0; i <= pockets; i++) {
                double t = (double)i / (double)Math.max(1, pockets);
                BlockPos center = pointOnLine(from, to, t).offset(
                    (int)Math.round(Math.sin(t * Math.PI * 3.0) * 3.0) + rng.nextInt(3) - 1,
                    rng.nextInt(3) - 1,
                    (int)Math.round(Math.cos(t * Math.PI * 2.0) * 3.0) + rng.nextInt(3) - 1
                );
                double radius = 4.0 + rng.nextDouble() * 2.2;
                carveRouteBlastPocket(level, min, size, mutations, center, radius, rng);
            }
        }

        private BlockPos pointOnLine(BlockPos from, BlockPos to, double t) {
            return new BlockPos(
                (int)Math.round(from.getX() + (to.getX() - from.getX()) * t),
                (int)Math.round(from.getY() + (to.getY() - from.getY()) * t),
                (int)Math.round(from.getZ() + (to.getZ() - from.getZ()) * t)
            );
        }

        private void carveRouteBlastPocket(
            ServerLevel level,
            BlockPos min,
            Vec3i size,
            Mutations mutations,
            BlockPos center,
            double radius,
            Rng rng
        ) {
            int r = (int)Math.ceil(radius);
            for (BlockPos p : BlockPos.betweenClosed(center.offset(-r, -r, -r), center.offset(r, r, r))) {
                if (!inside(min, size, p)) {
                    continue;
                }
                double dx = (p.getX() - center.getX()) / radius;
                double dy = (p.getY() - center.getY()) / (radius * 0.82);
                double dz = (p.getZ() - center.getZ()) / radius;
                double threshold = 0.88 + rng.nextDouble() * 0.32;
                if (dx * dx + dy * dy + dz * dz <= threshold &&
                    isExplosionBreakable(level.getBlockState(p), mutations.getGlobal(level, min, p))) {
                    mutations.set(p, Blocks.AIR.defaultBlockState());
                }
            }
        }

        private void settleExposedRouteFluids(
            ServerLevel level, BlockPos min, Vec3i size, Mutations mutations,
            BlockPos center, int scanRadius
        ) {
            ArrayDeque<FluidFlowNode> queue = new ArrayDeque<>();
            Map<Long, Integer> bestBudget = new HashMap<>();
            for (BlockPos p : BlockPos.betweenClosed(
                center.offset(-scanRadius, -scanRadius, -scanRadius),
                center.offset(scanRadius, scanRadius, scanRadius))) {
                if (!inside(min, size, p)) {
                    continue;
                }
                BlockState state = currentBlockState(level, mutations, p);
                Block fluid = state.is(Blocks.WATER) ? Blocks.WATER
                    : state.is(Blocks.LAVA) ? Blocks.LAVA : null;
                if (fluid != null) {
                    int budget = fluid == Blocks.WATER ? 7 : 3;
                    queue.addLast(new FluidFlowNode(p.immutable(), fluid, budget));
                    bestBudget.put(p.asLong(), budget);
                }
            }
            int processed = 0;
            while (!queue.isEmpty() && processed++ < 12000) {
                FluidFlowNode node = queue.removeFirst();
                BlockPos below = node.pos.below();
                if (tryFlowRouteFluid(level, min, size, mutations, below, node.fluidBlock)) {
                    long key = below.asLong();
                    if (bestBudget.getOrDefault(key, -1) < node.horizontalBudget) {
                        bestBudget.put(key, node.horizontalBudget);
                        queue.addLast(new FluidFlowNode(below, node.fluidBlock, node.horizontalBudget));
                    }
                    continue;
                }
                if (node.horizontalBudget <= 0) {
                    continue;
                }
                for (Direction direction : Direction.Plane.HORIZONTAL) {
                    BlockPos next = node.pos.relative(direction);
                    if (!tryFlowRouteFluid(level, min, size, mutations, next, node.fluidBlock)) {
                        continue;
                    }
                    int budget = node.horizontalBudget - 1;
                    long key = next.asLong();
                    if (bestBudget.getOrDefault(key, -1) < budget) {
                        bestBudget.put(key, budget);
                        queue.addLast(new FluidFlowNode(next, node.fluidBlock, budget));
                    }
                }
            }
        }

        private boolean tryFlowRouteFluid(
            ServerLevel level, BlockPos min, Vec3i size, Mutations mutations,
            BlockPos target, Block fluidBlock
        ) {
            if (!inside(min, size, target)) {
                return false;
            }
            BlockState state = currentBlockState(level, mutations, target);
            if (state.is(fluidBlock)) {
                return true;
            }
            if (!state.isAir() && !state.getCollisionShape(level, target).isEmpty()) {
                return false;
            }
            mutations.set(target, fluidBlock.defaultBlockState());
            return true;
        }

        private static boolean isExplosionBreakable(BlockState base, BlockState current) {
            BlockState state = current == null ? base : current;
            return !state.isAir()
                && !state.is(Blocks.BEDROCK)
                && !state.is(Blocks.OBSIDIAN)
                && !state.is(Blocks.END_PORTAL_FRAME)
                && !state.is(Blocks.END_PORTAL);
        }

        private static boolean inside(BlockPos min, Vec3i size, BlockPos pos) {
            return pos.getX() >= min.getX() && pos.getX() < min.getX() + size.getX()
                && pos.getY() >= min.getY() && pos.getY() < min.getY() + size.getY()
                && pos.getZ() >= min.getZ() && pos.getZ() < min.getZ() + size.getZ();
        }

        private static SyntheticEntity endermanAt(BlockPos pos, String carriedBlockState) {
            SyntheticEntity entity = simpleMob("minecraft:enderman", pos, 0.0F, false);
            if (carriedBlockState != null && !carriedBlockState.isBlank()) {
                entity.data.put("carriedBlockState", blockStateTagFromString(carriedBlockState));
            }
            return entity;
        }

        private static CompoundTag blockStateTagFromString(String stateName) {
            CompoundTag tag = new CompoundTag();
            int bracket = stateName.indexOf('[');
            if (bracket < 0) {
                tag.putString("Name", stateName);
                return tag;
            }
            tag.putString("Name", stateName.substring(0, bracket));
            CompoundTag properties = new CompoundTag();
            String body = stateName.substring(bracket + 1, stateName.length() - 1);
            for (String part : body.split(",")) {
                int eq = part.indexOf('=');
                if (eq > 0) {
                    properties.putString(part.substring(0, eq), part.substring(eq + 1));
                }
            }
            tag.put("Properties", properties);
            return tag;
        }

        private static SyntheticEntity simpleMob(String id, BlockPos pos, float yaw, boolean dead) {
            SyntheticEntity entity = new SyntheticEntity(id, pos.getX() + 0.5, pos.getY(), pos.getZ() + 0.5, yaw, 0.0F);
            if (dead) {
                entity.data.putFloat("Health", 0.0F);
                entity.data.putShort("DeathTime", (short)19);
            } else if (id.equals("minecraft:snow_golem")) {
                entity.data.putFloat("Health", 4.0F);
            } else if (id.equals("minecraft:creeper")) {
                entity.data.putFloat("Health", 20.0F);
                entity.data.putShort("Fuse", (short)1);
            } else if (id.equals("minecraft:skeleton")) {
                entity.data.putFloat("Health", 20.0F);
            } else if (id.equals("minecraft:ender_dragon")) {
                entity.data.putFloat("Health", 62.0F);
            }
            return entity;
        }

        private static SyntheticEntity endCrystalAt(BlockPos pos) {
            SyntheticEntity entity = new SyntheticEntity(
                "minecraft:end_crystal",
                pos.getX() + 0.5,
                pos.getY(),
                pos.getZ() + 0.5,
                0.0F,
                0.0F
            );
            entity.data.putFloat("Health", 1.0F);
            return entity;
        }

        private static SyntheticEntity dyingDragonAt(BlockPos pos, float yaw) {
            SyntheticEntity entity = new SyntheticEntity(
                "minecraft:ender_dragon",
                pos.getX() + 0.5,
                pos.getY(),
                pos.getZ() + 0.5,
                yaw,
                0.0F
            );
            entity.data.putFloat("Health", 0.0F);
            entity.data.putShort("DeathTime", (short)0);
            entity.data.putInt("DragonDeathTime", 0);
            entity.data.putInt("DragonPhase", EnderDragonPhase.DYING.getId());
            return entity;
        }

        private static final class WorldWriteCounts {
            final int blocks;
            final int entities;

            WorldWriteCounts(int blocks, int entities) {
                this.blocks = blocks;
                this.entities = entities;
            }
        }

        private static final class PendingWorldReplay {
            final ServerLevel level;
            final String name;
            final Mutations mutations;

            PendingWorldReplay(ServerLevel level, String name, Mutations mutations) {
                this.level = level;
                this.name = name;
                this.mutations = mutations;
            }
        }

        private static final class RouteReplayMoment {
            final int segment;
            final long pumpkinId;
            final double years;
            final double golemCreatedYear;
            final boolean pickupHasCoords;
            final BlockPos pickup;
            final BlockPos golem;
            final BlockPos blast;
            final boolean flameArrow;

            RouteReplayMoment(int segment, long pumpkinId, double years, double golemCreatedYear,
                              boolean pickupHasCoords,
                              BlockPos pickup, BlockPos golem, BlockPos blast, boolean flameArrow) {
                this.segment = segment;
                this.pumpkinId = pumpkinId;
                this.years = years;
                this.golemCreatedYear = golemCreatedYear;
                this.pickupHasCoords = pickupHasCoords;
                this.pickup = pickup;
                this.golem = golem;
                this.blast = blast;
                this.flameArrow = flameArrow;
            }
        }

        private static final class Mutations {
            final Map<BlockPos, BlockState> blocks = new LinkedHashMap<>();
            final List<SyntheticEntity> entities = new ArrayList<>();
            final List<BlockPos> routeBlastCenters = new ArrayList<>();
            final List<BlockPos> routeUsefulBlastCenters = new ArrayList<>();
            final List<BlockPos> routeUndergroundMissCenters = new ArrayList<>();
            final List<BlockPos> routeSurfaceMissCenters = new ArrayList<>();
            final String summary;

            Mutations(String summary) {
                this.summary = summary;
            }

            static Mutations none() {
                return new Mutations("clean vanilla capture");
            }

            void set(BlockPos global, BlockState state) {
                this.blocks.put(global.immutable(), state);
            }

            void addEntity(SyntheticEntity entity) {
                this.entities.add(entity);
            }

            BlockState getGlobal(ServerLevel level, BlockPos min, BlockPos global) {
                return this.blocks.get(global);
            }
        }

        private static final class SyntheticEntity {
            final String id;
            final double x;
            final double y;
            final double z;
            final float yaw;
            final float pitch;
            final CompoundTag data = new CompoundTag();

            SyntheticEntity(String id, double x, double y, double z, float yaw, float pitch) {
                this.id = id;
                this.x = x;
                this.y = y;
                this.z = z;
                this.yaw = yaw;
                this.pitch = pitch;
            }

            CompoundTag toTag(BlockPos min) {
                double localX = this.x - min.getX();
                double localY = this.y - min.getY();
                double localZ = this.z - min.getZ();
                CompoundTag tag = new CompoundTag();
                tag.putString("Id", this.id);
                ListTag pos = new ListTag();
                pos.add(DoubleTag.valueOf(localX));
                pos.add(DoubleTag.valueOf(localY));
                pos.add(DoubleTag.valueOf(localZ));
                tag.put("Pos", pos);
                ListTag rotation = new ListTag();
                rotation.add(FloatTag.valueOf(this.yaw));
                rotation.add(FloatTag.valueOf(this.pitch));
                tag.put("Rotation", rotation);

                CompoundTag entityData = new CompoundTag();
                ListTag dataPos = new ListTag();
                dataPos.add(DoubleTag.valueOf(localX));
                dataPos.add(DoubleTag.valueOf(localY));
                dataPos.add(DoubleTag.valueOf(localZ));
                entityData.put("Pos", dataPos);
                ListTag dataRotation = new ListTag();
                dataRotation.add(FloatTag.valueOf(this.yaw));
                dataRotation.add(FloatTag.valueOf(this.pitch));
                entityData.put("Rotation", dataRotation);
                for (String key : this.data.getAllKeys()) {
                    entityData.put(key, this.data.get(key).copy());
                }
                tag.put("Data", entityData);
                return tag;
            }

            CompoundTag toWorldEntityTag() {
                CompoundTag tag = new CompoundTag();
                tag.putString("id", this.id);
                ListTag pos = new ListTag();
                pos.add(DoubleTag.valueOf(this.x));
                pos.add(DoubleTag.valueOf(this.y));
                pos.add(DoubleTag.valueOf(this.z));
                tag.put("Pos", pos);
                ListTag rotation = new ListTag();
                rotation.add(FloatTag.valueOf(this.yaw));
                rotation.add(FloatTag.valueOf(this.pitch));
                tag.put("Rotation", rotation);
                for (String key : this.data.getAllKeys()) {
                    tag.put(key, this.data.get(key).copy());
                }
                tag.putUUID("UUID", UUID.randomUUID());
                return tag;
            }
        }

        private static final class Rng {
            private long state;

            Rng(long seed) {
                this.state = seed == 0L ? 0x9E3779B97F4A7C15L : seed;
            }

            int nextInt(int bound) {
                if (bound <= 0) {
                    return 0;
                }
                long value = nextLong() >>> 1;
                return (int)(value % bound);
            }

            double nextDouble() {
                return (nextLong() >>> 11) * 0x1.0p-53;
            }

            private long nextLong() {
                long z = (this.state += 0x9E3779B97F4A7C15L);
                z = (z ^ (z >>> 30)) * 0xBF58476D1CE4E5B9L;
                z = (z ^ (z >>> 27)) * 0x94D049BB133111EBL;
                return z ^ (z >>> 31);
            }
        }

        private void forceChunks(ServerLevel level, BlockPos min, Vec3i size) {
            int minChunkX = SectionPos.blockToSectionCoord(min.getX());
            int minChunkZ = SectionPos.blockToSectionCoord(min.getZ());
            int maxChunkX = SectionPos.blockToSectionCoord(min.getX() + size.getX() - 1);
            int maxChunkZ = SectionPos.blockToSectionCoord(min.getZ() + size.getZ() - 1);
            for (int cz = minChunkZ; cz <= maxChunkZ; cz++) {
                for (int cx = minChunkX; cx <= maxChunkX; cx++) {
                    level.getChunk(cx, cz, ChunkStatus.FULL, true);
                }
            }
        }

        private void forceChunk(ServerLevel level, BlockPos pos) {
            level.getChunk(
                SectionPos.blockToSectionCoord(pos.getX()),
                SectionPos.blockToSectionCoord(pos.getZ()),
                ChunkStatus.FULL,
                true
            );
        }

        @Override
        public int getOperatorUserPermissionLevel() {
            return 4;
        }

        @Override
        public int getFunctionCompilationLevel() {
            return 2;
        }

        @Override
        public boolean shouldRconBroadcast() {
            return false;
        }

        @Override
        protected SampleLogger getTickTimeLogger() {
            return this.tickLogger;
        }

        @Override
        public boolean isTickTimeLoggingEnabled() {
            return false;
        }

        @Override
        public net.minecraft.SystemReport fillServerSystemReport(net.minecraft.SystemReport report) {
            report.setDetail("Type", () -> "MCMacro vanilla export server");
            return report;
        }

        @Override
        public boolean isDedicatedServer() {
            return false;
        }

        @Override
        public int getRateLimitPacketsPerSecond() {
            return 0;
        }

        @Override
        public boolean isEpollEnabled() {
            return false;
        }

        @Override
        public boolean isCommandBlockEnabled() {
            return true;
        }

        @Override
        public boolean isPublished() {
            return false;
        }

        @Override
        public boolean shouldInformAdmins() {
            return false;
        }

        @Override
        public boolean isSingleplayerOwner(GameProfile profile) {
            return false;
        }
    }

    private static final class Options {
        final long seed;
        final Path outDir;
        final Path runDir;
        final String worldName;
        final int searchRadiusChunks;
        final Set<String> only;
        final boolean writeWorld;
        @Nullable final BlockPos strongholdPortal;
        @Nullable final Path replayJsonl;

        private Options(long seed, Path outDir, Path runDir, String worldName, int searchRadiusChunks, Set<String> only,
                        boolean writeWorld, @Nullable BlockPos strongholdPortal, @Nullable Path replayJsonl) {
            this.seed = seed;
            this.outDir = outDir;
            this.runDir = runDir;
            this.worldName = worldName;
            this.searchRadiusChunks = searchRadiusChunks;
            this.only = only;
            this.writeWorld = writeWorld;
            this.strongholdPortal = strongholdPortal;
            this.replayJsonl = replayJsonl;
        }

        boolean includes(String name) {
            return this.only.isEmpty() || this.only.contains(name);
        }

        static Options parse(String[] args) {
            long seed = 1L;
            Path outDir = Paths.get("../MCMacro/schems/vanilla_examples");
            Path runDir = Paths.get("../MCMacro/worlds/vanilla_export");
            String worldName = "MCMacroVanillaWorld";
            int searchRadius = DEFAULT_SEARCH_RADIUS_CHUNKS;
            Set<String> only = new HashSet<>();
            boolean writeWorld = false;
            Integer strongholdPortalX = null;
            Integer strongholdPortalY = null;
            Integer strongholdPortalZ = null;
            Path replayJsonl = null;

            for (int i = 0; i < args.length; i++) {
                String arg = args[i];
                if ("--seed".equals(arg) && i + 1 < args.length) {
                    seed = Long.parseLong(args[++i]);
                } else if ("--out".equals(arg) && i + 1 < args.length) {
                    outDir = Paths.get(args[++i]);
                } else if ("--run-dir".equals(arg) && i + 1 < args.length) {
                    runDir = Paths.get(args[++i]);
                } else if ("--world".equals(arg) && i + 1 < args.length) {
                    worldName = args[++i];
                } else if ("--search-radius-chunks".equals(arg) && i + 1 < args.length) {
                    searchRadius = Integer.parseInt(args[++i]);
                } else if ("--only".equals(arg) && i + 1 < args.length) {
                    only.addAll(Arrays.asList(args[++i].split(",")));
                } else if ("--write-world".equals(arg)) {
                    writeWorld = true;
                } else if ("--stronghold-portal-x".equals(arg) && i + 1 < args.length) {
                    strongholdPortalX = Integer.parseInt(args[++i]);
                } else if ("--stronghold-portal-y".equals(arg) && i + 1 < args.length) {
                    strongholdPortalY = Integer.parseInt(args[++i]);
                } else if ("--stronghold-portal-z".equals(arg) && i + 1 < args.length) {
                    strongholdPortalZ = Integer.parseInt(args[++i]);
                } else if ("--replay-jsonl".equals(arg) && i + 1 < args.length) {
                    replayJsonl = Paths.get(args[++i]);
                } else if ("--help".equals(arg) || "-h".equals(arg)) {
                    System.out.println("Usage: gradlew exportMCMacroVanillaExamples -PmcmacroSeed=123 -PmcmacroOut=../MCMacro/schems/vanilla_examples -PmcmacroOnly=outpost,mansion,stronghold,end -PmcmacroWriteWorld=true");
                    System.exit(0);
                }
            }

            only.removeIf(String::isBlank);
            boolean anyPortalCoordinate = strongholdPortalX != null || strongholdPortalY != null || strongholdPortalZ != null;
            boolean allPortalCoordinates = strongholdPortalX != null && strongholdPortalY != null && strongholdPortalZ != null;
            if (anyPortalCoordinate && !allPortalCoordinates) {
                throw new IllegalArgumentException("Stronghold portal target requires X, Y, and Z");
            }
            BlockPos strongholdPortal = allPortalCoordinates
                ? new BlockPos(strongholdPortalX, strongholdPortalY, strongholdPortalZ)
                : null;
            return new Options(seed, outDir, runDir, worldName, searchRadius, only, writeWorld,
                               strongholdPortal, replayJsonl);
        }
    }
}
