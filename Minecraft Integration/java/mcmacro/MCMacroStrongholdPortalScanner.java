package mcmacro;

import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;
import net.minecraft.SharedConstants;
import net.minecraft.core.BlockPos;
import net.minecraft.server.Bootstrap;
import net.minecraft.util.RandomSource;
import net.minecraft.world.level.ChunkPos;
import net.minecraft.world.level.levelgen.WorldgenRandom;
import net.minecraft.world.level.levelgen.XoroshiroRandomSource;
import net.minecraft.world.level.levelgen.structure.BoundingBox;
import net.minecraft.world.level.levelgen.structure.StructurePiece;
import net.minecraft.world.level.levelgen.structure.pieces.StructurePiecesBuilder;
import net.minecraft.world.level.levelgen.structure.structures.StrongholdPieces;

/**
 * High-speed 12-eye stronghold candidate scanner for MCMacro.
 *
 * This deliberately avoids chunk terrain generation. It reproduces vanilla
 * stronghold ring positions before biome snapping and vanilla stronghold piece
 * layout, then applies the portal-frame eye chance using the same 10% eye rule.
 *
 * Output rows are candidates, not final proof. A later verifier should load the
 * candidate seed in vanilla worldgen and inspect the actual generated portal
 * frames before the seed is treated as canonical for the simulation.
 */
public final class MCMacroStrongholdPortalScanner {
    private static final int STRONGHOLD_DISTANCE = 32;
    private static final int STRONGHOLD_SPREAD = 3;
    private static final int STRONGHOLD_COUNT = 128;
    private static final double FULL_PORTAL_CHANCE_PER_ROOM = 1.0e-12;
    private static final Object STRONGHOLD_PIECE_LOCK = new Object();

    private MCMacroStrongholdPortalScanner() {
    }

    public static void main(String[] args) throws Exception {
        SharedConstants.tryDetectVersion();
        Bootstrap.bootStrap();
        Bootstrap.validate();
        Options options = Options.parse(args);
        if (options.help) {
            Options.printUsage();
            return;
        }
        Files.createDirectories(options.out.getParent() == null ? Paths.get(".") : options.out.getParent());
        long startNanos = System.nanoTime();
        AtomicLong nextSeed = new AtomicLong(options.startSeed);
        AtomicLong scanned = new AtomicLong();
        AtomicLong candidates = new AtomicLong();
        AtomicReference<Throwable> workerFailure = new AtomicReference<>();
        Object writeLock = new Object();

        try (BufferedWriter writer = Files.newBufferedWriter(options.out)) {
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_header\""
                + ",\"mode\":\"candidate_prefilter\""
                + ",\"minecraft\":\"1.21.4\""
                + ",\"start_seed\":" + options.startSeed
                + ",\"count\":" + options.count
                + ",\"strongholds_per_seed\":" + STRONGHOLD_COUNT
                + ",\"ring_biome_snap\":false"
                + ",\"note\":\"Fast prefilter only: stronghold chunks are pre-biome-snap and portal eyes are sampled without full chunk decoration verification.\""
                + "}\n");

            List<Thread> threads = new ArrayList<>();
            int threadCount = Math.max(1, options.threads);
            for (int t = 0; t < threadCount; ++t) {
                Thread thread = new Thread(() -> {
                    try {
                        for (;;) {
                            if (workerFailure.get() != null) {
                                return;
                            }
                            long offset = nextSeed.getAndIncrement() - options.startSeed;
                            if (offset < 0 || offset >= options.count) {
                                return;
                            }
                            long seed = options.startSeed + offset;
                            scanSeed(seed, writer, writeLock, candidates);
                            long done = scanned.incrementAndGet();
                            if (options.progress > 0 && done % options.progress == 0) {
                                double seconds = (System.nanoTime() - startNanos) / 1.0e9;
                                double rate = seconds > 0.0 ? done / seconds : 0.0;
                                System.out.printf(
                                    "scanned %,d / %,d seeds, candidates %,d, %.0f seeds/sec%n",
                                    done,
                                    options.count,
                                    candidates.get(),
                                    rate
                                );
                            }
                        }
                    } catch (Throwable t1) {
                        workerFailure.compareAndSet(null, t1);
                    }
                }, "mcmacro-12eye-scan-" + t);
                thread.start();
                threads.add(thread);
            }
            for (Thread thread : threads) {
                thread.join();
            }
            if (workerFailure.get() != null) {
                throw new RuntimeException("stronghold portal scan worker failed", workerFailure.get());
            }
            double seconds = (System.nanoTime() - startNanos) / 1.0e9;
            writer.write("{\"kind\":\"mcmacro_12_eye_scan_summary\""
                + ",\"mode\":\"candidate_prefilter\""
                + ",\"seeds_scanned\":" + scanned.get()
                + ",\"candidate_count\":" + candidates.get()
                + ",\"elapsed_seconds\":" + String.format(java.util.Locale.ROOT, "%.6f", seconds)
                + ",\"expected_world_candidate_rate\":" + String.format(java.util.Locale.ROOT, "%.12e", STRONGHOLD_COUNT * FULL_PORTAL_CHANCE_PER_ROOM)
                + "}\n");
            System.out.printf(
                "scan complete: %,d seeds, %,d candidates, %.3fs, %.0f seeds/sec%n",
                scanned.get(),
                candidates.get(),
                seconds,
                seconds > 0.0 ? scanned.get() / seconds : 0.0
            );
        }
    }

    private static void scanSeed(long seed, BufferedWriter writer, Object writeLock, AtomicLong candidates) {
        List<ChunkPos> strongholds = approximateStrongholdChunks(seed);
        for (int i = 0; i < strongholds.size(); ++i) {
            ChunkPos chunk = strongholds.get(i);
            EyeProbe eyes = samplePortalEyes(seed, chunk);
            if (eyes.eyeCount == 12) {
                PortalProbe probe = generateStrongholdProbe(seed, chunk);
                String portalCenter = probe == null
                    ? "null"
                    : "[" + probe.center.getX() + "," + probe.center.getY() + "," + probe.center.getZ() + "]";
                String portalBox = probe == null
                    ? "null"
                    : "[" + probe.box.minX() + "," + probe.box.minY() + "," + probe.box.minZ()
                    + "," + probe.box.maxX() + "," + probe.box.maxY() + "," + probe.box.maxZ() + "]";
                long n = candidates.incrementAndGet();
                String row = "{\"kind\":\"mcmacro_12_eye_candidate\""
                    + ",\"candidate_index\":" + n
                    + ",\"seed\":" + seed
                    + ",\"stronghold_index\":" + i
                    + ",\"start_chunk\":[" + chunk.x + "," + chunk.z + "]"
                    + ",\"portal_center\":" + portalCenter
                    + ",\"portal_room_box\":" + portalBox
                    + ",\"eye_chunk\":[" + eyes.chunk.x + "," + eyes.chunk.z + "]"
                    + ",\"eye_count\":12"
                    + ",\"eyes\":\"" + eyes.bits + "\""
                    + ",\"verification\":\"required\""
                    + "}\n";
                synchronized (writeLock) {
                    try {
                        writer.write(row);
                        writer.flush();
                    } catch (IOException ex) {
                        throw new RuntimeException(ex);
                    }
                }
            }
        }
    }

    private static PortalProbe generateStrongholdProbe(long seed, ChunkPos chunk) {
        synchronized (STRONGHOLD_PIECE_LOCK) {
            return generateStrongholdProbeLocked(seed, chunk);
        }
    }

    private static PortalProbe generateStrongholdProbeLocked(long seed, ChunkPos chunk) {
        WorldgenRandom random = new WorldgenRandom(new net.minecraft.world.level.levelgen.LegacyRandomSource(0L));
        int attempt = 0;
        StructurePiecesBuilder builder = new StructurePiecesBuilder();
        StrongholdPieces.StartPiece startPiece;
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
            builder.moveBelowSeaLevel(63, -64, random, 10);
        } while ((builder.isEmpty() || startPiece.portalRoomPiece == null) && attempt < 16);

        if (startPiece.portalRoomPiece == null) {
            return null;
        }
        BoundingBox box = startPiece.portalRoomPiece.getBoundingBox();
        return new PortalProbe(box, box.getCenter());
    }

    private static EyeProbe samplePortalEyes(long seed, ChunkPos eyeChunk) {
        WorldgenRandom random = new WorldgenRandom(new XoroshiroRandomSource(0L));
        long decorationSeed = random.setDecorationSeed(seed, eyeChunk.getMinBlockX(), eyeChunk.getMinBlockZ());
        random.setFeatureSeed(decorationSeed, 0, 0);

        // Approximate the deterministic stronghold-room block-selector calls
        // that occur before the portal-frame HAS_EYE rolls in PortalRoom.
        burnPortalRoomPreEyeRandom(random);

        int eyes = 0;
        StringBuilder bits = new StringBuilder(12);
        for (int i = 0; i < 12; ++i) {
            boolean hasEye = random.nextFloat() > 0.9F;
            if (hasEye) {
                eyes++;
                bits.append('1');
            } else {
                bits.append('0');
            }
        }
        return new EyeProbe(eyeChunk, eyes, bits.toString());
    }

    private static void burnPortalRoomPreEyeRandom(RandomSource random) {
        // Only SmoothStoneSelector boundary blocks consume random floats. These
        // are the PortalRoom generateBox calls before the frame rolls, evaluated
        // over the full room rather than per clipped chunk.
        burnBoxBoundary(random, 1, 6, 1, 1, 6, 14);
        burnBoxBoundary(random, 9, 6, 1, 9, 6, 14);
        burnBoxBoundary(random, 2, 6, 1, 8, 6, 2);
        burnBoxBoundary(random, 2, 6, 14, 8, 6, 14);
        burnBoxBoundary(random, 1, 1, 1, 2, 1, 4);
        burnBoxBoundary(random, 8, 1, 1, 9, 1, 4);
        burnBoxBoundary(random, 3, 1, 8, 7, 1, 12);
        burnBoxBoundary(random, 4, 1, 5, 6, 1, 7);
        burnBoxBoundary(random, 4, 2, 6, 6, 2, 7);
        burnBoxBoundary(random, 4, 3, 7, 6, 3, 7);
    }

    private static void burnBoxBoundary(RandomSource random, int minX, int minY, int minZ, int maxX, int maxY, int maxZ) {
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

    private static List<ChunkPos> approximateStrongholdChunks(long seed) {
        ArrayList<ChunkPos> positions = new ArrayList<>(STRONGHOLD_COUNT);
        RandomSource random = RandomSource.create();
        random.setSeed(seed);
        double angle = random.nextDouble() * Math.PI * 2.0;
        int ringIndex = 0;
        int placedInRing = 0;
        int spread = STRONGHOLD_SPREAD;
        for (int i = 0; i < STRONGHOLD_COUNT; ++i) {
            double distance = (double)(4 * STRONGHOLD_DISTANCE + STRONGHOLD_DISTANCE * ringIndex * 6)
                + (random.nextDouble() - 0.5) * (double)STRONGHOLD_DISTANCE * 2.5;
            int chunkX = (int)Math.round(Math.cos(angle) * distance);
            int chunkZ = (int)Math.round(Math.sin(angle) * distance);
            positions.add(new ChunkPos(chunkX, chunkZ));
            angle += (Math.PI * 2) / (double)spread;
            if (++placedInRing == spread) {
                ringIndex++;
                placedInRing = 0;
                spread += 2 * spread / (ringIndex + 1);
                spread = Math.min(spread, STRONGHOLD_COUNT - i);
                angle += random.nextDouble() * Math.PI * 2.0;
            }
        }
        return positions;
    }

    private record PortalProbe(BoundingBox box, BlockPos center) {
    }

    private record EyeProbe(ChunkPos chunk, int eyeCount, String bits) {
    }

    private static final class Options {
        long startSeed = 0L;
        long count = 1_000_000L;
        int threads = Math.max(1, Runtime.getRuntime().availableProcessors());
        long progress = 100_000L;
        Path out = Paths.get("../MCMacro/stronghold_12_eye_candidates.jsonl");
        boolean help;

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
                } else if ("--threads".equals(arg) && i + 1 < args.length) {
                    options.threads = Integer.parseInt(args[++i]);
                } else if ("--progress".equals(arg) && i + 1 < args.length) {
                    options.progress = Long.parseLong(args[++i]);
                } else if ("--out".equals(arg) && i + 1 < args.length) {
                    options.out = Paths.get(args[++i]);
                } else {
                    throw new IllegalArgumentException("Unknown or incomplete argument: " + arg);
                }
            }
            if (options.count < 0) {
                throw new IllegalArgumentException("--count must be non-negative");
            }
            if (options.threads < 1) {
                options.threads = 1;
            }
            return options;
        }

        static void printUsage() {
            System.out.println("Usage: gradlew scanMCMacroStrongholdPortals "
                + "-PmcmacroScanStart=0 -PmcmacroScanCount=1000000 "
                + "-PmcmacroScanOut=../MCMacro/stronghold_12_eye_candidates.jsonl");
            System.out.println("Direct args: --start-seed N --count N --threads N --out PATH --progress N");
        }
    }
}
