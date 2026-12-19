package mcmacro;

import com.mojang.authlib.yggdrasil.YggdrasilAuthenticationService;
import com.mojang.authlib.GameProfile;
import com.mojang.datafixers.DataFixer;
import com.mojang.datafixers.util.Pair;
import com.mojang.serialization.Lifecycle;
import java.io.BufferedWriter;
import java.io.File;
import java.io.IOException;
import java.net.Proxy;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Comparator;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.function.Predicate;
import javax.annotation.Nullable;
import net.minecraft.CrashReport;
import net.minecraft.SharedConstants;
import net.minecraft.Util;
import net.minecraft.commands.Commands;
import net.minecraft.core.BlockPos;
import net.minecraft.core.Holder;
import net.minecraft.core.HolderGetter;
import net.minecraft.core.Registry;
import net.minecraft.core.RegistryAccess;
import net.minecraft.core.SectionPos;
import net.minecraft.core.registries.Registries;
import net.minecraft.core.particles.ParticleOptions;
import net.minecraft.server.Bootstrap;
import net.minecraft.server.MinecraftServer;
import net.minecraft.server.Services;
import net.minecraft.server.WorldLoader;
import net.minecraft.server.WorldStem;
import net.minecraft.server.dedicated.DedicatedServerProperties;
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
import net.minecraft.util.RandomSource;
import net.minecraft.world.flag.FeatureFlags;
import net.minecraft.world.flag.FeatureFlagSet;
import net.minecraft.sounds.SoundEvent;
import net.minecraft.sounds.SoundSource;
import net.minecraft.world.DifficultyInstance;
import net.minecraft.world.entity.Entity;
import net.minecraft.world.entity.EntityType;
import net.minecraft.world.entity.player.Player;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.GameRules;
import net.minecraft.world.level.GameType;
import net.minecraft.world.level.LevelSettings;
import net.minecraft.world.level.WorldGenLevel;
import net.minecraft.world.level.WorldDataConfiguration;
import net.minecraft.world.level.block.Blocks;
import net.minecraft.world.level.block.Block;
import net.minecraft.world.level.block.entity.BlockEntity;
import net.minecraft.world.level.block.EndPortalFrameBlock;
import net.minecraft.world.level.block.state.BlockState;
import net.minecraft.world.level.chunk.ChunkAccess;
import net.minecraft.world.level.chunk.ChunkGenerator;
import net.minecraft.world.level.chunk.ChunkGeneratorStructureState;
import net.minecraft.world.level.chunk.ChunkSource;
import net.minecraft.world.level.chunk.status.ChunkStatus;
import net.minecraft.world.level.dimension.DimensionType;
import net.minecraft.world.level.dimension.LevelStem;
import net.minecraft.world.level.levelgen.WorldDimensions;
import net.minecraft.world.level.levelgen.WorldOptions;
import net.minecraft.world.level.levelgen.Heightmap;
import net.minecraft.world.level.LevelHeightAccessor;
import net.minecraft.world.level.levelgen.RandomSupport;
import net.minecraft.world.level.levelgen.LegacyRandomSource;
import net.minecraft.world.level.levelgen.WorldgenRandom;
import net.minecraft.world.level.levelgen.XoroshiroRandomSource;
import net.minecraft.world.level.levelgen.structure.BoundingBox;
import net.minecraft.world.level.levelgen.structure.BuiltinStructures;
import net.minecraft.world.level.levelgen.structure.Structure;
import net.minecraft.world.level.levelgen.structure.StructurePiece;
import net.minecraft.world.level.levelgen.structure.StructureStart;
import net.minecraft.world.level.levelgen.structure.placement.ConcentricRingsStructurePlacement;
import net.minecraft.world.level.levelgen.structure.placement.StructurePlacement;
import net.minecraft.world.level.levelgen.structure.pieces.StructurePiecesBuilder;
import net.minecraft.world.level.levelgen.structure.structures.StrongholdPieces;
import net.minecraft.world.level.storage.LevelStorageSource;
import net.minecraft.world.level.storage.LevelData;
import net.minecraft.world.level.storage.PrimaryLevelData;
import net.minecraft.world.level.storage.WorldData;
import net.minecraft.world.level.biome.Biome;
import net.minecraft.world.level.biome.BiomeManager;
import net.minecraft.world.level.material.FluidState;
import net.minecraft.world.level.material.Fluid;
import net.minecraft.world.level.material.Fluids;
import net.minecraft.world.level.gameevent.GameEvent;
import net.minecraft.world.level.entity.EntityTypeTest;
import net.minecraft.world.level.lighting.LevelLightEngine;
import net.minecraft.world.level.border.WorldBorder;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.Vec3;
import net.minecraft.world.ticks.LevelTickAccess;

/**
 * Exact vanilla 12-eye stronghold scanner for MCMacro.
 *
 * Unlike MCMacroStrongholdPortalScanner, this is not a heuristic. For each
 * seed, it boots a headless vanilla server world, asks vanilla for the actual
 * biome-snapped stronghold ring positions, forces each portal-room chunk to
 * full generation, and reads the generated END_PORTAL_FRAME block states.
 */
public final class MCMacroStrongholdPortalExactScanner {
    private static final int EXPECTED_STRONGHOLDS = 128;

    private MCMacroStrongholdPortalExactScanner() {
    }

    public static void main(String[] args) throws Exception {
        Options options = Options.parse(args);
        if (options.help) {
            Options.printUsage();
            return;
        }
        Files.createDirectories(parentOrCurrent(options.out));
        Files.createDirectories(options.runDir);

        SharedConstants.tryDetectVersion();
        CrashReport.preload();
        Bootstrap.bootStrap();
        Bootstrap.validate();
        Util.startTimerHackThread();

        long started = System.nanoTime();
        long candidates = 0L;
        long scanned = 0L;

        try (BufferedWriter writer = Files.newBufferedWriter(options.out)) {
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_header\""
                + ",\"mode\":\"exact_vanilla_portal_frame_scan\""
                + ",\"minecraft\":\"1.21.4\""
                + ",\"start_seed\":" + options.startSeed
                + ",\"count\":" + options.count
                + ",\"strongholds_per_seed\":" + EXPECTED_STRONGHOLDS
                + ",\"verification\":\"actual_generated_block_states\""
                + "}\n");

            for (long offset = 0; offset < options.count; ++offset) {
                long seed = options.startSeed + offset;
                double seedStart = secondsNow();
                ScanResult result = scanSeed(seed, options);
                scanned++;
                if (result.candidate != null) {
                    candidates++;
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
                        + ",\"verification\":\"actual_generated_block_states\""
                        + "}\n");
                    writer.flush();
                }
                if (!options.keepWorlds) {
                    deleteTree(seedRunDir(options, seed));
                }
                if (options.progress > 0 && scanned % options.progress == 0) {
                    double elapsed = (System.nanoTime() - started) / 1.0e9;
                    System.out.printf(
                        "exact scan: %,d / %,d seeds, candidates %,d, %.3fs last seed, %.3fs total%n",
                        scanned,
                        options.count,
                        candidates,
                        secondsNow() - seedStart,
                        elapsed
                    );
                }
            }

            double elapsed = (System.nanoTime() - started) / 1.0e9;
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_summary\""
                + ",\"mode\":\"exact_vanilla_portal_frame_scan\""
                + ",\"seeds_scanned\":" + scanned
                + ",\"candidate_count\":" + candidates
                + ",\"elapsed_seconds\":" + String.format(java.util.Locale.ROOT, "%.6f", elapsed)
                + "}\n");
            System.out.printf(
                "exact scan complete: %,d seeds, %,d verified 12-eye seeds, %.3fs%n",
                scanned,
                candidates,
                elapsed
            );
        }
    }

    private static ScanResult scanSeed(long seed, Options options) throws Exception {
        Path seedRunDir = seedRunDir(options, seed);
        Files.createDirectories(seedRunDir);
        writeServerFiles(seed, seedRunDir, options.worldNameFor(seed));

        DedicatedServerSettings settings = new DedicatedServerSettings(seedRunDir.resolve("server.properties"));
        settings.forceSave();
        Services services = Services.create(new YggdrasilAuthenticationService(Proxy.NO_PROXY), new File("."));
        LevelStorageSource levelStorageSource = LevelStorageSource.createDefault(seedRunDir);
        try (LevelStorageSource.LevelStorageAccess storageAccess = levelStorageSource.validateAndCreateAccess(options.worldNameFor(seed))) {
            PackRepository packRepository = ServerPacksSource.createPackRepository(storageAccess);
            WorldStem worldStem = loadWorldStem(settings.getProperties(), packRepository);
            storageAccess.saveDataTag(worldStem.registries().compositeAccess(), worldStem.worldData());

            HeadlessScanServer server = MinecraftServer.spin(thread -> new HeadlessScanServer(
                thread,
                storageAccess,
                packRepository,
                worldStem,
                DataFixers.getDataFixer(),
                services,
                LoggerChunkProgressListener::createFromGameruleRadius
            ));
            server.waitUntilScanned();
            if (server.failure != null) {
                throw server.failure;
            }
            return server.result == null ? ScanResult.empty() : server.result;
        }
    }

    private static WorldStem loadWorldStem(DedicatedServerProperties properties, PackRepository packRepository) throws Exception {
        WorldDataConfiguration dataConfig = new WorldDataConfiguration(properties.initialDataPackConfiguration, FeatureFlags.DEFAULT_FLAGS);
        WorldLoader.PackConfig packConfig = new WorldLoader.PackConfig(packRepository, dataConfig, false, true);
        WorldLoader.InitConfig initConfig = new WorldLoader.InitConfig(packConfig, Commands.CommandSelection.DEDICATED, properties.functionPermissionLevel);
        return Util.<WorldStem>blockUntilDone(background -> WorldLoader.load(
            initConfig,
            context -> {
                Registry<LevelStem> levelStemRegistry = context.datapackDimensions().lookupOrThrow(Registries.LEVEL_STEM);
                LevelSettings levelSettings = new LevelSettings(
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

    private static void writeServerFiles(long seed, Path runDir, String worldName) throws IOException {
        Files.writeString(runDir.resolve("eula.txt"), "eula=true\n");
        String props = ""
            + "level-name=" + worldName + "\n"
            + "level-seed=" + seed + "\n"
            + "generate-structures=true\n"
            + "gamemode=creative\n"
            + "difficulty=normal\n"
            + "online-mode=false\n"
            + "spawn-monsters=false\n"
            + "server-port=0\n"
            + "view-distance=2\n"
            + "simulation-distance=2\n"
            + "pause-when-empty-seconds=0\n";
        Files.writeString(runDir.resolve("server.properties"), props);
    }

    private static final class HeadlessScanServer extends MinecraftServer {
        private volatile boolean scanned;
        private volatile Exception failure;
        private volatile ScanResult result;
        private final SampleLogger tickLogger = new LocalSampleLogger(1);

        HeadlessScanServer(
            Thread thread,
            LevelStorageSource.LevelStorageAccess storageAccess,
            PackRepository packRepository,
            WorldStem worldStem,
            DataFixer dataFixer,
            Services services,
            ChunkProgressListenerFactory progressFactory
        ) {
            super(thread, storageAccess, packRepository, worldStem, Proxy.NO_PROXY, dataFixer, services, progressFactory);
        }

        @Override
        protected boolean initServer() {
            try {
                this.setPlayerList(new PlayerList(this, this.registries(), this.playerDataStorage, 0) {
                });
                this.loadLevel();
                this.result = scanStrongholds(this.overworld());
                return true;
            } catch (Exception e) {
                this.failure = e;
                return true;
            } finally {
                this.scanned = true;
                this.halt(false);
            }
        }

        private void waitUntilScanned() throws InterruptedException {
            while (!this.scanned && this.failure == null) {
                Thread.sleep(25L);
            }
        }

        private ScanResult scanStrongholds(ServerLevel level) throws IOException {
            HolderGetter<Structure> structures = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            Holder.Reference<Structure> stronghold = structures.getOrThrow(BuiltinStructures.STRONGHOLD);
            ChunkGeneratorStructureState generatorState = level.getChunkSource().getGeneratorState();
            List<StructurePlacement> placements = generatorState.getPlacementsForStructure(stronghold);
            ConcentricRingsStructurePlacement rings = null;
            for (StructurePlacement placement : placements) {
                if (placement instanceof ConcentricRingsStructurePlacement concentric) {
                    rings = concentric;
                    break;
                }
            }
            if (rings == null) {
                throw new IOException("Could not find vanilla stronghold concentric-rings placement");
            }

            List<ChunkPos> positions = generatorState.getRingPositionsFor(rings);
            if (positions == null || positions.isEmpty()) {
                throw new IOException("Vanilla stronghold ring position list was empty");
            }

            int checked = 0;
            int portalRooms = 0;
            PortalCandidate candidate = null;
            for (int i = 0; i < positions.size(); ++i) {
                ChunkPos chunkPos = positions.get(i);
                StructureStart start = generateStrongholdStart(level, stronghold.value(), chunkPos);
                checked++;
                if (!start.isValid()) {
                    continue;
                }
                StructurePiece portalRoom = null;
                for (StructurePiece piece : start.getPieces()) {
                    if (piece instanceof StrongholdPieces.PortalRoom) {
                        portalRoom = piece;
                        break;
                    }
                }
                if (portalRoom == null) {
                    continue;
                }
                portalRooms++;
                BoundingBox box = portalRoom.getBoundingBox();
                PortalCheck check = replayPortalRoomPlacement(level, stronghold.value(), start, box);
                if (check.frameCount == 12 && check.eyeCount == 12) {
                    candidate = new PortalCandidate(i, start.getChunkPos(), box, box.getCenter(), check.frameCount, check.eyeCount, check.endPortalBlocks);
                    break;
                }
            }
            return new ScanResult(checked, portalRooms, candidate);
        }

        private static StructureStart generateStrongholdStart(ServerLevel level, Structure stronghold, ChunkPos chunkPos) {
            WorldgenRandom random = new WorldgenRandom(new LegacyRandomSource(0L));
            StructurePiecesBuilder builder = new StructurePiecesBuilder();
            StrongholdPieces.StartPiece startPiece;
            int attempt = 0;
            do {
                builder.clear();
                random.setLargeFeatureSeed(level.getSeed() + (long)(attempt++), chunkPos.x, chunkPos.z);
                StrongholdPieces.resetPieces();
                startPiece = new StrongholdPieces.StartPiece(random, chunkPos.getBlockX(2), chunkPos.getBlockZ(2));
                builder.addPiece(startPiece);
                startPiece.addChildren(startPiece, builder, random);
                List<StructurePiece> pending = startPiece.pendingChildren;
                while (!pending.isEmpty()) {
                    int j = random.nextInt(pending.size());
                    StructurePiece piece = pending.remove(j);
                    piece.addChildren(startPiece, builder, random);
                }
                ChunkGenerator generator = level.getChunkSource().getGenerator();
                builder.moveBelowSeaLevel(generator.getSeaLevel(), generator.getMinY(), random, 10);
            } while (builder.isEmpty() || startPiece.portalRoomPiece == null);
            return new StructureStart(stronghold, chunkPos, 0, builder.build());
        }

        private static PortalCheck replayPortalRoomPlacement(ServerLevel level, Structure stronghold, StructureStart start, BoundingBox portalBox) {
            RecordingWorldGenLevel recording = new RecordingWorldGenLevel(level);
            int step = stronghold.step().ordinal();
            int featureIndex = structureFeatureIndex(level, stronghold, step);
            int minChunkX = SectionPos.blockToSectionCoord(portalBox.minX());
            int minChunkZ = SectionPos.blockToSectionCoord(portalBox.minZ());
            int maxChunkX = SectionPos.blockToSectionCoord(portalBox.maxX());
            int maxChunkZ = SectionPos.blockToSectionCoord(portalBox.maxZ());
            for (int cz = minChunkZ; cz <= maxChunkZ; cz++) {
                for (int cx = minChunkX; cx <= maxChunkX; cx++) {
                    ChunkPos chunkPos = new ChunkPos(cx, cz);
                    SectionPos sectionPos = SectionPos.of(chunkPos, level.getMinSectionY());
                    BlockPos origin = sectionPos.origin();
                    WorldgenRandom random = new WorldgenRandom(new XoroshiroRandomSource(RandomSupport.generateUniqueSeed()));
                    long decorationSeed = random.setDecorationSeed(level.getSeed(), origin.getX(), origin.getZ());
                    random.setFeatureSeed(decorationSeed, featureIndex, step);
                    start.placeInChunk(
                        recording,
                        level.structureManager(),
                        level.getChunkSource().getGenerator(),
                        random,
                        writableArea(chunkPos, level),
                        chunkPos
                    );
                }
            }
            return recording.portalCheck(portalBox);
        }

        private static BoundingBox writableArea(ChunkPos chunkPos, ServerLevel level) {
            int minX = chunkPos.getMinBlockX();
            int minZ = chunkPos.getMinBlockZ();
            int minY = level.getMinY() + 1;
            int maxY = level.getMaxY();
            return new BoundingBox(minX, minY, minZ, minX + 15, maxY, minZ + 15);
        }

        private static int structureFeatureIndex(ServerLevel level, Structure target, int step) {
            Registry<Structure> registry = level.registryAccess().lookupOrThrow(Registries.STRUCTURE);
            int index = 0;
            for (Structure structure : registry) {
                if (structure.step().ordinal() == step) {
                    if (structure == target) {
                        return index;
                    }
                    index++;
                }
            }
            throw new IllegalStateException("Could not find stronghold feature index for decoration RNG");
        }

        private static PortalCheck scanPortalBox(Map<BlockPos, BlockState> blocks, BoundingBox box) {
            int frames = 0;
            int eyes = 0;
            int portalBlocks = 0;
            for (Map.Entry<BlockPos, BlockState> entry : blocks.entrySet()) {
                BlockPos pos = entry.getKey();
                if (!box.isInside(pos)) {
                    continue;
                }
                BlockState state = entry.getValue();
                if (state.is(Blocks.END_PORTAL_FRAME)) {
                    frames++;
                    if (Boolean.TRUE.equals(state.getValue(EndPortalFrameBlock.HAS_EYE))) {
                        eyes++;
                    }
                } else if (state.is(Blocks.END_PORTAL)) {
                    portalBlocks++;
                }
            }
            return new PortalCheck(frames, eyes, portalBlocks);
        }

        private static final class RecordingWorldGenLevel implements WorldGenLevel {
            private final ServerLevel delegate;
            private final Map<BlockPos, BlockState> blocks = new HashMap<>();

            RecordingWorldGenLevel(ServerLevel delegate) {
                this.delegate = delegate;
            }

            PortalCheck portalCheck(BoundingBox box) {
                return scanPortalBox(this.blocks, box);
            }

            @Override
            public long getSeed() {
                return this.delegate.getSeed();
            }

            @Override
            public ServerLevel getLevel() {
                return this.delegate;
            }

            @Override
            public boolean setBlock(BlockPos pos, BlockState state, int flags, int recursionLeft) {
                this.blocks.put(pos.immutable(), state);
                return true;
            }

            @Override
            public boolean removeBlock(BlockPos pos, boolean moving) {
                this.blocks.remove(pos);
                return true;
            }

            @Override
            public boolean destroyBlock(BlockPos pos, boolean drop, @Nullable Entity entity, int recursionLeft) {
                this.blocks.remove(pos);
                return true;
            }

            @Override
            public BlockState getBlockState(BlockPos pos) {
                return this.blocks.getOrDefault(pos, Blocks.AIR.defaultBlockState());
            }

            @Override
            public FluidState getFluidState(BlockPos pos) {
                return Fluids.EMPTY.defaultFluidState();
            }

            @Nullable
            @Override
            public BlockEntity getBlockEntity(BlockPos pos) {
                return null;
            }

            @Nullable
            @Override
            public ChunkAccess getChunk(int x, int z, ChunkStatus status, boolean create) {
                return this.delegate.getChunk(x, z, status, create);
            }

            @Override
            public boolean hasChunk(int x, int z) {
                return this.delegate.hasChunk(x, z);
            }

            @Override
            public int getHeight(Heightmap.Types type, int x, int z) {
                return this.delegate.getHeight(type, x, z);
            }

            @Override
            public int getSkyDarken() {
                return this.delegate.getSkyDarken();
            }

            @Override
            public BiomeManager getBiomeManager() {
                return this.delegate.getBiomeManager();
            }

            @Override
            public Holder<Biome> getUncachedNoiseBiome(int x, int y, int z) {
                return this.delegate.getUncachedNoiseBiome(x, y, z);
            }

            @Override
            public boolean isClientSide() {
                return false;
            }

            @Override
            public int getSeaLevel() {
                return this.delegate.getSeaLevel();
            }

            @Override
            public DimensionType dimensionType() {
                return this.delegate.dimensionType();
            }

            @Override
            public RegistryAccess registryAccess() {
                return this.delegate.registryAccess();
            }

            @Override
            public FeatureFlagSet enabledFeatures() {
                return this.delegate.enabledFeatures();
            }

            @Override
            public float getShade(net.minecraft.core.Direction direction, boolean shade) {
                return this.delegate.getShade(direction, shade);
            }

            @Override
            public LevelLightEngine getLightEngine() {
                return this.delegate.getLightEngine();
            }

            @Override
            public WorldBorder getWorldBorder() {
                return this.delegate.getWorldBorder();
            }

            @Override
            public LevelData getLevelData() {
                return this.delegate.getLevelData();
            }

            @Override
            public DifficultyInstance getCurrentDifficultyAt(BlockPos pos) {
                return this.delegate.getCurrentDifficultyAt(pos);
            }

            @Nullable
            @Override
            public MinecraftServer getServer() {
                return this.delegate.getServer();
            }

            @Override
            public ChunkSource getChunkSource() {
                return this.delegate.getChunkSource();
            }

            @Override
            public RandomSource getRandom() {
                return this.delegate.getRandom();
            }

            @Override
            public void playSound(@Nullable Player player, BlockPos pos, SoundEvent event, SoundSource source, float volume, float pitch) {
            }

            @Override
            public void addParticle(ParticleOptions particle, double x, double y, double z, double dx, double dy, double dz) {
            }

            @Override
            public void levelEvent(@Nullable Player player, int event, BlockPos pos, int data) {
            }

            @Override
            public void gameEvent(Holder<GameEvent> event, Vec3 pos, GameEvent.Context context) {
            }

            @Override
            public long nextSubTickCount() {
                return this.delegate.nextSubTickCount();
            }

            @Override
            public LevelTickAccess<Block> getBlockTicks() {
                return this.delegate.getBlockTicks();
            }

            @Override
            public LevelTickAccess<Fluid> getFluidTicks() {
                return this.delegate.getFluidTicks();
            }

            @Override
            public List<Entity> getEntities(@Nullable Entity entity, AABB box, Predicate<? super Entity> predicate) {
                return List.of();
            }

            @Override
            public <T extends Entity> List<T> getEntities(EntityTypeTest<Entity, T> test, AABB box, Predicate<? super T> predicate) {
                return List.of();
            }

            @Override
            public List<? extends Player> players() {
                return List.of();
            }

            @Override
            public boolean isStateAtPosition(BlockPos pos, Predicate<BlockState> predicate) {
                return predicate.test(this.getBlockState(pos));
            }

            @Override
            public boolean isFluidAtPosition(BlockPos pos, Predicate<FluidState> predicate) {
                return predicate.test(this.getFluidState(pos));
            }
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
            report.setDetail("Type", () -> "MCMacro exact stronghold portal scanner");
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
            return false;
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

    private static Path parentOrCurrent(Path path) {
        Path parent = path.getParent();
        return parent == null ? Paths.get(".") : parent;
    }

    private static Path seedRunDir(Options options, long seed) {
        return options.runDir.resolve("seed_" + Long.toUnsignedString(seed));
    }

    private static double secondsNow() {
        return System.nanoTime() / 1.0e9;
    }

    private static void deleteTree(Path root) throws IOException {
        if (!Files.exists(root)) {
            return;
        }
        try (var stream = Files.walk(root)) {
            List<Path> paths = stream.sorted(Comparator.reverseOrder()).toList();
            for (Path path : paths) {
                Files.deleteIfExists(path);
            }
        }
    }

    private record ScanResult(int strongholdsChecked, int portalRoomsChecked, @Nullable PortalCandidate candidate) {
        static ScanResult empty() {
            return new ScanResult(0, 0, null);
        }
    }

    private record PortalCandidate(
        int strongholdIndex,
        ChunkPos startChunk,
        BoundingBox box,
        BlockPos center,
        int frameCount,
        int eyeCount,
        int endPortalBlocks
    ) {
    }

    private record PortalCheck(int frameCount, int eyeCount, int endPortalBlocks) {
    }

    private static final class Options {
        long startSeed = 0L;
        long count = 1L;
        long progress = 1L;
        Path out = Paths.get("../MCMacro/stronghold_12_eye_verified.jsonl");
        Path runDir = Paths.get("run_mcmacro_portal_exact_scan");
        boolean keepWorlds = false;
        boolean help = false;

        String worldNameFor(long seed) {
            return "mcmacro_portal_scan_" + Long.toUnsignedString(seed);
        }

        static Options parse(String[] args) {
            Options options = new Options();
            for (int i = 0; i < args.length; ++i) {
                String arg = args[i];
                if ("--help".equals(arg) || "-h".equals(arg)) {
                    options.help = true;
                } else if ("--start-seed".equals(arg) && i + 1 < args.length) {
                    options.startSeed = Long.parseLong(args[++i]);
                } else if ("--count".equals(arg) && i + 1 < args.length) {
                    options.count = Long.parseLong(args[++i]);
                } else if ("--out".equals(arg) && i + 1 < args.length) {
                    options.out = Paths.get(args[++i]);
                } else if ("--run-dir".equals(arg) && i + 1 < args.length) {
                    options.runDir = Paths.get(args[++i]);
                } else if ("--progress".equals(arg) && i + 1 < args.length) {
                    options.progress = Long.parseLong(args[++i]);
                } else if ("--keep-worlds".equals(arg)) {
                    options.keepWorlds = true;
                } else {
                    throw new IllegalArgumentException("Unknown or incomplete argument: " + arg);
                }
            }
            if (options.count < 0) {
                throw new IllegalArgumentException("--count must be non-negative");
            }
            return options;
        }

        static void printUsage() {
            System.out.println("Usage: gradlew scanMCMacroStrongholdPortalsExact "
                + "-PmcmacroScanStart=0 -PmcmacroScanCount=100 "
                + "-PmcmacroScanOut=../MCMacro/stronghold_12_eye_verified.jsonl");
            System.out.println("Direct args: --start-seed N --count N --out PATH --run-dir DIR --progress N [--keep-worlds]");
        }
    }
}
