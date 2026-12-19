#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define JAVA_MULT 25214903917ULL
#define JAVA_ADD 11ULL
#define JAVA_MASK ((1ULL << 48) - 1ULL)

#define STRONGHOLD_DISTANCE 32
#define STRONGHOLD_SPREAD 3
#define STRONGHOLD_COUNT 128
#define STRONGHOLD_STEP 5
#define STRONGHOLD_FEATURE_INDEX 0
#define XRSR_MIX1 0xbf58476d1ce4e5b9ULL
#define XRSR_MIX2 0x94d049bb133111ebULL
#define XRSR_SILVER_RATIO 0x6a09e667f3bcc909ULL
#define XRSR_GOLDEN_RATIO 0x9e3779b97f4a7c15ULL
#define PORTAL_ROOM_FEATURE_SALT 40019ULL
#define EYE_PRESENT_TOP24_THRESHOLD 0xe66667ULL

typedef struct {
    uint64_t seed;
} JavaRandom;

typedef struct {
    uint64_t lo;
    uint64_t hi;
} Xrsr128;

typedef struct {
    Xrsr128 elem[128];
} XrsrMatrix;

typedef struct {
    int x;
    int z;
} ChunkPos;

static XrsrMatrix g_pre_eye_skip;
static int g_pre_eye_rolls = 0;

typedef struct {
    int64_t start;
    int64_t count;
    int64_t stride;
    int64_t progress;
    int chunk_radius;
    int max_offsets;
    const char *out_path;
    const char *state_path;
    bool reset;
} Options;

static int64_t parse_i64(const char *text) {
    return (int64_t)strtoll(text, NULL, 10);
}

static void jr_set_seed(JavaRandom *rng, int64_t seed) {
    rng->seed = ((uint64_t)seed ^ JAVA_MULT) & JAVA_MASK;
}

static int32_t jr_next(JavaRandom *rng, int bits) {
    rng->seed = (rng->seed * JAVA_MULT + JAVA_ADD) & JAVA_MASK;
    return (int32_t)(rng->seed >> (48 - bits));
}

static int32_t jr_next_int(JavaRandom *rng, int32_t bound) {
    if (bound <= 0) {
        return 0;
    }
    if ((bound & -bound) == bound) {
        return (int32_t)(((int64_t)bound * (int64_t)jr_next(rng, 31)) >> 31);
    }
    int32_t bits;
    int32_t value;
    do {
        bits = jr_next(rng, 31);
        value = bits % bound;
    } while (bits - value + (bound - 1) < 0);
    return value;
}

static int64_t jr_next_long(JavaRandom *rng) {
    uint64_t hi = (uint32_t)jr_next(rng, 32);
    uint64_t lo = (uint32_t)jr_next(rng, 32);
    return (int64_t)((hi << 32) + lo);
}

static double jr_next_double(JavaRandom *rng) {
    uint64_t a = (uint64_t)jr_next(rng, 26);
    uint64_t b = (uint64_t)jr_next(rng, 27);
    return (double)((a << 27) + b) / (double)(1ULL << 53);
}

static float jr_next_float(JavaRandom *rng) {
    return (float)jr_next(rng, 24) / (float)(1 << 24);
}

static uint64_t rol64(uint64_t value, int bits) {
    return (value << bits) | (value >> (64 - bits));
}

static uint64_t mix64(uint64_t value) {
    value = (value ^ (value >> 30)) * XRSR_MIX1;
    value = (value ^ (value >> 27)) * XRSR_MIX2;
    return value ^ (value >> 31);
}

static void xrsr_seed(Xrsr128 *rng, uint64_t seed) {
    seed ^= XRSR_SILVER_RATIO;
    rng->lo = mix64(seed);
    rng->hi = mix64(seed + XRSR_GOLDEN_RATIO);
}

static void xrsr_next_state(Xrsr128 *rng) {
    rng->hi ^= rng->lo;
    rng->lo = rol64(rng->lo, 49) ^ rng->hi ^ (rng->hi << 21);
    rng->hi = rol64(rng->hi, 28);
}

static uint64_t xrsr_long(Xrsr128 *rng) {
    uint64_t result = rol64(rng->lo + rng->hi, 17) + rng->lo;
    xrsr_next_state(rng);
    return result;
}

static uint64_t xrsr_next_long_java_style(Xrsr128 *rng) {
    int64_t high = (int64_t)(int32_t)(xrsr_long(rng) >> 32);
    int64_t low = (int64_t)(int32_t)(xrsr_long(rng) >> 32);
    return (uint64_t)((high << 32) + low);
}

static void xrsr_matrix_identity(XrsrMatrix *matrix) {
    for (int i = 0; i < 64; i++) {
        matrix->elem[i].lo = 1ULL << i;
        matrix->elem[i].hi = 0;
    }
    for (int i = 0; i < 64; i++) {
        matrix->elem[i + 64].lo = 0;
        matrix->elem[i + 64].hi = 1ULL << i;
    }
}

static void xrsr_matrix_next(XrsrMatrix *matrix) {
    for (int i = 0; i < 128; i++) {
        xrsr_next_state(&matrix->elem[i]);
    }
}

static void xrsr_apply_matrix(Xrsr128 *rng, const XrsrMatrix *matrix) {
    Xrsr128 in = *rng;
    Xrsr128 out = {0, 0};
    for (int i = 0; i < 64; i++) {
        if ((in.lo >> i) & 1ULL) {
            out.lo ^= matrix->elem[i].lo;
            out.hi ^= matrix->elem[i].hi;
        }
    }
    for (int i = 0; i < 64; i++) {
        if ((in.hi >> i) & 1ULL) {
            out.lo ^= matrix->elem[i + 64].lo;
            out.hi ^= matrix->elem[i + 64].hi;
        }
    }
    *rng = out;
}

static void xrsr_matrix_compose(XrsrMatrix *matrix, const XrsrMatrix *after) {
    XrsrMatrix before = *matrix;
    XrsrMatrix transform = *after;
    for (int i = 0; i < 128; i++) {
        matrix->elem[i] = before.elem[i];
        xrsr_apply_matrix(&matrix->elem[i], &transform);
    }
}

static void xrsr_matrix_skip(XrsrMatrix *matrix, int rolls) {
    XrsrMatrix power;
    xrsr_matrix_identity(matrix);
    xrsr_matrix_identity(&power);
    xrsr_matrix_next(&power);

    while (rolls > 0) {
        if (rolls & 1) {
            xrsr_matrix_compose(matrix, &power);
        }
        rolls >>= 1;
        if (rolls > 0) {
            xrsr_matrix_compose(&power, &power);
        }
    }
}

static uint64_t xrsr_decoration_seed(uint64_t world_seed, int origin_x, int origin_z) {
    Xrsr128 rng;
    xrsr_seed(&rng, world_seed);
    uint64_t a = xrsr_next_long_java_style(&rng) | 1ULL;
    uint64_t b = xrsr_next_long_java_style(&rng) | 1ULL;
    return ((uint64_t)(int64_t)origin_x * a + (uint64_t)(int64_t)origin_z * b) ^ world_seed;
}

static void stronghold_ring_positions(int64_t seed, ChunkPos out[STRONGHOLD_COUNT]) {
    JavaRandom rng;
    jr_set_seed(&rng, seed);
    double angle = jr_next_double(&rng) * M_PI * 2.0;
    int placed_in_ring = 0;
    int ring = 0;
    int spread = STRONGHOLD_SPREAD;

    for (int index = 0; index < STRONGHOLD_COUNT; index++) {
        double radius = (double)(4 * STRONGHOLD_DISTANCE + STRONGHOLD_DISTANCE * ring * 6)
            + (jr_next_double(&rng) - 0.5) * (double)STRONGHOLD_DISTANCE * 2.5;
        int x = (int)llround(cos(angle) * radius);
        int z = (int)llround(sin(angle) * radius);
        out[index].x = x;
        out[index].z = z;

        angle += (M_PI * 2.0) / (double)spread;
        placed_in_ring++;
        if (placed_in_ring == spread) {
            ring++;
            placed_in_ring = 0;
            spread += 2 * spread / (ring + 1);
            int remaining = STRONGHOLD_COUNT - index - 1;
            if (spread > remaining) {
                spread = remaining;
            }
            angle += jr_next_double(&rng) * M_PI * 2.0;
        }
    }
}

static void consume_xrsr_selector_box(Xrsr128 *rng, int min_x, int min_y, int min_z, int max_x, int max_y, int max_z, int *rolls) {
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            for (int z = min_z; z <= max_z; z++) {
                if (y == min_y || y == max_y || x == min_x || x == max_x || z == min_z || z == max_z) {
                    (void)xrsr_long(rng);
                    (*rolls)++;
                }
            }
        }
    }
}

static int count_selector_box(int min_x, int min_y, int min_z, int max_x, int max_y, int max_z) {
    int rolls = 0;
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            for (int z = min_z; z <= max_z; z++) {
                if (y == min_y || y == max_y || x == min_x || x == max_x || z == min_z || z == max_z) {
                    rolls++;
                }
            }
        }
    }
    return rolls;
}

static int portal_room_pre_eye_roll_count(void) {
    int rolls = 0;
    rolls += count_selector_box(0, 0, 0, 10, 7, 15);
    rolls += count_selector_box(1, 6, 1, 1, 6, 14);
    rolls += count_selector_box(9, 6, 1, 9, 6, 14);
    rolls += count_selector_box(2, 6, 1, 8, 6, 2);
    rolls += count_selector_box(2, 6, 14, 8, 6, 14);
    rolls += count_selector_box(1, 1, 1, 2, 1, 4);
    rolls += count_selector_box(8, 1, 1, 9, 1, 4);
    rolls += count_selector_box(3, 1, 8, 7, 1, 12);
    rolls += count_selector_box(4, 1, 5, 6, 1, 7);
    rolls += count_selector_box(4, 2, 6, 6, 2, 7);
    rolls += count_selector_box(4, 3, 7, 6, 3, 7);
    return rolls;
}

static int consume_portal_room_pre_eye_random(Xrsr128 *rng) {
    int rolls = 0;
    consume_xrsr_selector_box(rng, 0, 0, 0, 10, 7, 15, &rolls);
    consume_xrsr_selector_box(rng, 1, 6, 1, 1, 6, 14, &rolls);
    consume_xrsr_selector_box(rng, 9, 6, 1, 9, 6, 14, &rolls);
    consume_xrsr_selector_box(rng, 2, 6, 1, 8, 6, 2, &rolls);
    consume_xrsr_selector_box(rng, 2, 6, 14, 8, 6, 14, &rolls);
    consume_xrsr_selector_box(rng, 1, 1, 1, 2, 1, 4, &rolls);
    consume_xrsr_selector_box(rng, 8, 1, 1, 9, 1, 4, &rolls);
    consume_xrsr_selector_box(rng, 3, 1, 8, 7, 1, 12, &rolls);
    consume_xrsr_selector_box(rng, 4, 1, 5, 6, 1, 7, &rolls);
    consume_xrsr_selector_box(rng, 4, 2, 6, 6, 2, 7, &rolls);
    consume_xrsr_selector_box(rng, 4, 3, 7, 6, 3, 7, &rolls);
    return rolls;
}

static bool chunk_stream_has_12_eye_window(int64_t seed, int chunk_x, int chunk_z, int max_offsets, int *offset_out) {
    (void)max_offsets;
    int origin_x = chunk_x << 4;
    int origin_z = chunk_z << 4;

    uint64_t decoration = xrsr_decoration_seed((uint64_t)seed, origin_x, origin_z);
    Xrsr128 rng;
    xrsr_seed(&rng, decoration + PORTAL_ROOM_FEATURE_SALT);

    xrsr_apply_matrix(&rng, &g_pre_eye_skip);
    for (int i = 0; i < 12; i++) {
        if ((xrsr_long(&rng) >> 40) < EYE_PRESENT_TOP24_THRESHOLD) {
            return false;
        }
    }
    *offset_out = g_pre_eye_rolls;
    return true;
}

static void usage(void) {
    puts("Usage: portal_scan.exe --count N [--start N] [--out FILE] [--state FILE]");
    puts("       [--chunk-radius N] [--scan-offsets N] [--progress N] [--reset]");
    puts("");
    puts("Native conservative 12-eye prefilter for modern Java stronghold portal RNG.");
    puts("It checks Xoroshiro portal-room eye rolls near stronghold ring chunks and");
    puts("emits seeds that must still be verified by the exact MCP-Reborn scanner.");
    puts("--scan-offsets is retained for script compatibility but ignored in modern mode.");
}

static int64_t read_state(const char *path, int64_t fallback) {
    if (path == NULL) {
        return fallback;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        return fallback;
    }
    char line[256];
    int64_t result = fallback;
    while (fgets(line, sizeof line, f)) {
        char *p = strstr(line, "next_seed=");
        if (p) {
            result = parse_i64(p + 10);
            break;
        }
    }
    fclose(f);
    return result;
}

static void write_state(const char *path, int64_t next_seed, const char *out_path) {
    if (path == NULL) {
        return;
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        return;
    }
    fprintf(f, "# MCMacro native 12-eye prefilter checkpoint\n");
    fprintf(f, "next_seed=%" PRId64 "\n", next_seed);
    fprintf(f, "out=%s\n", out_path ? out_path : "");
    fclose(f);
}

static int parse_options(int argc, char **argv, Options *opt) {
    opt->start = 0;
    opt->count = 100000;
    opt->stride = 1;
    opt->progress = 10000;
    opt->chunk_radius = 0;
    opt->max_offsets = 512;
    opt->out_path = "stronghold_12_eye_native_prefilter.jsonl";
    opt->state_path = NULL;
    opt->reset = false;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help") || !strcmp(arg, "-h")) {
            usage();
            exit(0);
        } else if ((!strcmp(arg, "--start") || !strcmp(arg, "--start-seed")) && i + 1 < argc) {
            opt->start = parse_i64(argv[++i]);
        } else if (!strcmp(arg, "--count") && i + 1 < argc) {
            opt->count = parse_i64(argv[++i]);
        } else if (!strcmp(arg, "--stride") && i + 1 < argc) {
            opt->stride = parse_i64(argv[++i]);
        } else if (!strcmp(arg, "--progress") && i + 1 < argc) {
            opt->progress = parse_i64(argv[++i]);
        } else if (!strcmp(arg, "--chunk-radius") && i + 1 < argc) {
            opt->chunk_radius = atoi(argv[++i]);
        } else if (!strcmp(arg, "--scan-offsets") && i + 1 < argc) {
            opt->max_offsets = atoi(argv[++i]);
        } else if (!strcmp(arg, "--out") && i + 1 < argc) {
            opt->out_path = argv[++i];
        } else if (!strcmp(arg, "--state") && i + 1 < argc) {
            opt->state_path = argv[++i];
        } else if (!strcmp(arg, "--reset")) {
            opt->reset = true;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", arg);
            return 1;
        }
    }

    if (opt->count < 0 || opt->stride < 1 || opt->chunk_radius < 0 || opt->max_offsets < 12) {
        fprintf(stderr, "Invalid scanner options.\n");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    Options opt;
    if (parse_options(argc, argv, &opt) != 0) {
        usage();
        return 2;
    }

    char default_state[1024];
    if (opt.state_path == NULL) {
        snprintf(default_state, sizeof default_state, "%s.state", opt.out_path);
        opt.state_path = default_state;
    }
    if (!opt.reset) {
        opt.start = read_state(opt.state_path, opt.start);
    }

    g_pre_eye_rolls = portal_room_pre_eye_roll_count();
    xrsr_matrix_skip(&g_pre_eye_skip, g_pre_eye_rolls);

    FILE *out = fopen(opt.out_path, opt.reset ? "wb" : "ab");
    if (!out) {
        fprintf(stderr, "Could not open output %s: %s\n", opt.out_path, strerror(errno));
        return 1;
    }

    clock_t begin = clock();
    fprintf(out,
        "{\"kind\":\"mcmacro_12_eye_prefilter_header\",\"mode\":\"native_c_xrsr_prefilter\","
        "\"minecraft\":\"1.21.x\",\"start_seed\":%" PRId64 ",\"count\":%" PRId64 ","
        "\"stride\":%" PRId64 ",\"chunk_radius\":%d,\"scan_offsets\":%d,"
        "\"rng\":\"xoroshiro_1_19_3_plus\",\"eye_threshold\":\"nextFloat_top24_gt_0_9\","
        "\"eye_rolls\":\"portal_room_pre_eye_consumed_then_12_exact_rolls\","
        "\"strongholds_per_seed\":%d,\"verification\":\"requires_direct_vanilla_structure_replay\"}\n",
        opt.start, opt.count, opt.stride, opt.chunk_radius, opt.max_offsets, STRONGHOLD_COUNT);
    fflush(out);

    int64_t candidates = 0;
    int64_t chunk_tests = 0;
    for (int64_t offset = 0; offset < opt.count; offset++) {
        int64_t seed = opt.start + offset * opt.stride;
        ChunkPos rings[STRONGHOLD_COUNT];
        stronghold_ring_positions(seed, rings);

        bool seed_hit = false;
        for (int si = 0; si < STRONGHOLD_COUNT && !seed_hit; si++) {
            for (int dz = -opt.chunk_radius; dz <= opt.chunk_radius && !seed_hit; dz++) {
                for (int dx = -opt.chunk_radius; dx <= opt.chunk_radius; dx++) {
                    int cx = rings[si].x + dx;
                    int cz = rings[si].z + dz;
                    int rng_offset = -1;
                    chunk_tests++;
                    if (chunk_stream_has_12_eye_window(seed, cx, cz, opt.max_offsets, &rng_offset)) {
                        fprintf(out,
                            "{\"kind\":\"mcmacro_12_eye_prefilter_seed\",\"seed\":%" PRId64 ","
                            "\"stronghold_index\":%d,\"ring_chunk\":[%d,%d],"
                            "\"candidate_chunk\":[%d,%d],\"pre_eye_rng_rolls\":%d,"
                            "\"chunk_radius\":%d,\"scan_offsets\":%d,"
                            "\"rng\":\"xoroshiro_1_19_3_plus\","
                            "\"verification\":\"requires_direct_vanilla_structure_replay\"}\n",
                            seed, si, rings[si].x, rings[si].z, cx, cz, rng_offset,
                            opt.chunk_radius, opt.max_offsets);
                        fflush(out);
                        candidates++;
                        seed_hit = true;
                        break;
                    }
                }
            }
        }

        write_state(opt.state_path, seed + opt.stride, opt.out_path);
        if (opt.progress > 0 && (offset + 1) % opt.progress == 0) {
            double elapsed = (double)(clock() - begin) / (double)CLOCKS_PER_SEC;
            double rate = elapsed > 0.0 ? (double)(offset + 1) / elapsed : 0.0;
            printf("native prefilter: %" PRId64 " / %" PRId64 " seeds, next seed %" PRId64
                   ", candidates %" PRId64 ", %.2f seeds/sec, chunk tests %" PRId64 "\n",
                   offset + 1, opt.count, seed + opt.stride, candidates, rate, chunk_tests);
        }
    }

    double elapsed = (double)(clock() - begin) / (double)CLOCKS_PER_SEC;
    fprintf(out,
        "{\"kind\":\"mcmacro_12_eye_prefilter_summary\",\"mode\":\"native_c_xrsr_prefilter\","
        "\"seeds_scanned\":%" PRId64 ",\"next_seed\":%" PRId64 ","
        "\"candidate_count\":%" PRId64 ",\"chunk_tests\":%" PRId64 ","
        "\"elapsed_seconds\":%.6f}\n",
        opt.count, opt.start + opt.count * opt.stride, candidates, chunk_tests, elapsed);
    fclose(out);
    printf("native prefilter complete: %" PRId64 " seeds, %" PRId64 " candidates, %.3fs\n",
           opt.count, candidates, elapsed);
    return 0;
}
