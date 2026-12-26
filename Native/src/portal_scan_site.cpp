#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <climits>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "../../Third Party/gaider12eye/src/lib.h"
#include "../../Third Party/gaider12eye/src/stronghold_generator/StrongholdGenerator.h"

#define XRSR_MIX1 0xbf58476d1ce4e5b9ULL
#define XRSR_MIX2 0x94d049bb133111ebULL
#define XRSR_SILVER_RATIO 0x6a09e667f3bcc909ULL
#define XRSR_GOLDEN_RATIO 0x9e3779b97f4a7c15ULL
#define PORTAL_ROOM_FEATURE_SALT 40019ULL
#define EYE_PRESENT_THRESHOLD 16602070326045573120ULL

struct Xrsr128 {
    uint64_t lo;
    uint64_t hi;
};

struct XrsrMatrix {
    Xrsr128 elem[128];
};

struct Options {
    uint64_t start_structure_seed = 0;
    uint64_t count = 65536;
    uint64_t progress = 4096;
    uint32_t batch = 4096;
    uint32_t strongholds = 1;
    uint32_t threads = 0;
    const char *gpu_mode = "auto";
    const char *out_path = "stronghold_12_eye_site_prefilter.jsonl";
    const char *state_path = nullptr;
    double max_seconds = 0.0;
    uint64_t stop_candidates = 0;
    bool reset = false;
    bool superflat = false;
    bool debug_world_seed_set = false;
    uint64_t debug_world_seed = 0;
};

struct CandidateLayout {
    uint64_t structure_seed;
    int16_t stronghold_index;
    int16_t start_chunk_x;
    int16_t start_chunk_z;
    int16_t portal_chunk_x;
    int16_t portal_chunk_z;
};

struct GpuLayout {
    uint64_t structure_seed;
    int32_t stronghold_index;
    int32_t start_chunk_x;
    int32_t start_chunk_z;
    int32_t portal_chunk_x;
    int32_t portal_chunk_z;
    int32_t pad0;
    int32_t pad1;
};

struct GpuHit {
    uint64_t world_seed;
    uint64_t structure_seed;
    uint32_t world_seed_high16;
    int32_t stronghold_index;
    int32_t start_chunk_x;
    int32_t start_chunk_z;
    int32_t portal_chunk_x;
    int32_t portal_chunk_z;
};

enum class ScanBackend {
    CPU,
    OpenCL
};

struct BatchResult {
    uint64_t world_seed_tests = 0;
    uint64_t candidates = 0;
    ScanBackend backend = ScanBackend::CPU;
};

static XrsrMatrix g_pre_eye_skip;
static Xrsr128 g_pre_eye_skip_nibbles[32][16];
static int g_pre_eye_rolls = 0;

static uint64_t parse_u64(const char *text) {
    return strtoull(text, nullptr, 10);
}

static uint32_t parse_u32(const char *text) {
    return (uint32_t)strtoul(text, nullptr, 10);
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

static void matrix_identity(XrsrMatrix *matrix) {
    for (int i = 0; i < 64; i++) {
        matrix->elem[i] = Xrsr128{1ULL << i, 0};
        matrix->elem[i + 64] = Xrsr128{0, 1ULL << i};
    }
}

static void matrix_next(XrsrMatrix *matrix) {
    for (int i = 0; i < 128; i++) {
        xrsr_next_state(&matrix->elem[i]);
    }
}

static void apply_matrix(Xrsr128 *rng, const XrsrMatrix *matrix) {
    Xrsr128 in = *rng;
    Xrsr128 out{0, 0};
    for (int i = 0; i < 64; i++) {
        if ((in.lo >> i) & 1ULL) {
            out.lo ^= matrix->elem[i].lo;
            out.hi ^= matrix->elem[i].hi;
        }
        if ((in.hi >> i) & 1ULL) {
            out.lo ^= matrix->elem[i + 64].lo;
            out.hi ^= matrix->elem[i + 64].hi;
        }
    }
    *rng = out;
}

static void compose_matrix(XrsrMatrix *matrix, const XrsrMatrix *after) {
    XrsrMatrix before = *matrix;
    XrsrMatrix transform = *after;
    for (int i = 0; i < 128; i++) {
        matrix->elem[i] = before.elem[i];
        apply_matrix(&matrix->elem[i], &transform);
    }
}

static void matrix_skip(XrsrMatrix *matrix, int rolls) {
    XrsrMatrix power;
    matrix_identity(matrix);
    matrix_identity(&power);
    matrix_next(&power);
    while (rolls > 0) {
        if (rolls & 1) {
            compose_matrix(matrix, &power);
        }
        rolls >>= 1;
        if (rolls > 0) {
            compose_matrix(&power, &power);
        }
    }
}

static void build_skip_nibble_table(const XrsrMatrix *matrix, Xrsr128 table[32][16]) {
    for (int nib = 0; nib < 32; nib++) {
        int base = nib * 4;
        table[nib][0] = Xrsr128{0, 0};
        for (int val = 1; val < 16; val++) {
            int lsb = val & -val;
            int bit = 0;
            while ((1 << bit) != lsb) {
                bit++;
            }
            int prev = val ^ lsb;
            table[nib][val].lo = table[nib][prev].lo ^ matrix->elem[base + bit].lo;
            table[nib][val].hi = table[nib][prev].hi ^ matrix->elem[base + bit].hi;
        }
    }
}

static inline void apply_skip_nibbles(Xrsr128 *rng, const Xrsr128 table[32][16]) {
    uint64_t in_lo = rng->lo;
    uint64_t in_hi = rng->hi;
    uint64_t out_lo = 0;
    uint64_t out_hi = 0;
    for (int nib = 0; nib < 16; nib++) {
        const Xrsr128 &a = table[nib][(in_lo >> (nib * 4)) & 0xFULL];
        const Xrsr128 &b = table[nib + 16][(in_hi >> (nib * 4)) & 0xFULL];
        out_lo ^= a.lo ^ b.lo;
        out_hi ^= a.hi ^ b.hi;
    }
    rng->lo = out_lo;
    rng->hi = out_hi;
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

static int portal_room_pre_eye_roll_count() {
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

static uint64_t xrsr_next_long_java_style(Xrsr128 *rng) {
    int64_t high = (int64_t)(int32_t)(xrsr_long(rng) >> 32);
    int64_t low = (int64_t)(int32_t)(xrsr_long(rng) >> 32);
    return (uint64_t)((high << 32) + low);
}

static uint64_t decoration_seed(uint64_t world_seed, int32_t chunk_x, int32_t chunk_z) {
    Xrsr128 rng;
    xrsr_seed(&rng, world_seed);
    uint64_t a = xrsr_next_long_java_style(&rng) | 1ULL;
    uint64_t b = xrsr_next_long_java_style(&rng) | 1ULL;
    int64_t origin_x = (int64_t)chunk_x << 4;
    int64_t origin_z = (int64_t)chunk_z << 4;
    return (uint64_t)origin_x * a + (uint64_t)origin_z * b ^ world_seed;
}

static bool has_12_eyes(uint64_t world_seed, int32_t portal_chunk_x, int32_t portal_chunk_z) {
    Xrsr128 rng;
    xrsr_seed(&rng, decoration_seed(world_seed, portal_chunk_x, portal_chunk_z) + PORTAL_ROOM_FEATURE_SALT);
    apply_skip_nibbles(&rng, g_pre_eye_skip_nibbles);
    for (int i = 0; i < 12; i++) {
        if ((xrsr_long(&rng) >> 40) < 0xe66667ULL) {
            return false;
        }
    }
    return true;
}

static bool has_12_eyes_sequential(uint64_t world_seed, int32_t portal_chunk_x, int32_t portal_chunk_z) {
    Xrsr128 rng;
    xrsr_seed(&rng, decoration_seed(world_seed, portal_chunk_x, portal_chunk_z) + PORTAL_ROOM_FEATURE_SALT);
    for (int i = 0; i < g_pre_eye_rolls; i++) {
        (void)xrsr_long(&rng);
    }
    for (int i = 0; i < 12; i++) {
        if ((xrsr_long(&rng) >> 40) < 0xe66667ULL) {
            return false;
        }
    }
    return true;
}

static void all_valid_stronghold_positions(uint64_t structure_seed, uint32_t count, bool superflat, std::vector<std::pair<int, int>> *out) {
    out->clear();
    count = std::min<uint32_t>(count, 128);
    stronghold_generator::Random random(superflat ? 0 : structure_seed);
    double angle = random.nextDouble() * 3.14159265358979323846 * 2.0;
    int placed_in_ring = 0;
    int ring = 0;
    int spread = 3;

    for (uint32_t index = 0; index < count; index++) {
        double distance = (double)(4 * 32 + 32 * ring * 6)
            + (random.nextDouble() - 0.5) * (double)32 * 2.5;
        int chunk_x = (int)std::round(std::cos(angle) * distance);
        int chunk_z = (int)std::round(std::sin(angle) * distance);
        stronghold_generator::Random biome_random(random.nextLong());

        if (superflat) {
            chunk_x = ((chunk_x << 4) + 8 - 112 + biome_random.nextInt(112 * 2 + 1)) >> 4;
            chunk_z = ((chunk_z << 4) + 8 - 112 + biome_random.nextInt(112 * 2 + 1)) >> 4;
        } else {
            int biome_center_x = ((chunk_x << 4) + 8) >> 2;
            int biome_center_z = ((chunk_z << 4) + 8) >> 2;
            int m = 0;
            for (int dz = -28; dz <= 28; dz++) {
                int biome_z = biome_center_z + dz;
                for (int dx = -28; dx <= 28; dx++) {
                    int biome_x = biome_center_x + dx;
                    if (m == 0 || biome_random.nextInt(m + 1) == 0) {
                        chunk_x = biome_x >> 2;
                        chunk_z = biome_z >> 2;
                    }
                    m++;
                }
            }
        }

        out->push_back({chunk_x, chunk_z});

        angle += (3.14159265358979323846 * 2.0) / (double)spread;
        if (++placed_in_ring == spread) {
            ring++;
            placed_in_ring = 0;
            spread += 2 * spread / (ring + 1);
            int remaining = 128 - (int)index - 1;
            if (spread > remaining) {
                spread = remaining;
            }
            angle += random.nextDouble() * 3.14159265358979323846 * 2.0;
        }
    }
}

static void append_layouts_for_stronghold(uint64_t structure_seed, int stronghold_index, int start_chunk_x, int start_chunk_z, std::vector<CandidateLayout> *out) {
    stronghold_generator::StrongholdGenerator generator;
    generator.generate((long long)structure_seed, start_chunk_x, start_chunk_z);
    stronghold_generator::Piece *portal = generator.portalRoomPiece;
    if (!portal) {
        return;
    }

    int min_chunk_x = portal->getWorldX(4, 9) >> 4;
    int max_chunk_x = portal->getWorldX(6, 11) >> 4;
    if (min_chunk_x > max_chunk_x) {
        std::swap(min_chunk_x, max_chunk_x);
    }
    int min_chunk_z = portal->getWorldZ(4, 9) >> 4;
    int max_chunk_z = portal->getWorldZ(6, 11) >> 4;
    if (min_chunk_z > max_chunk_z) {
        std::swap(min_chunk_z, max_chunk_z);
    }

    for (int chunk_x = min_chunk_x; chunk_x <= max_chunk_x; chunk_x++) {
        for (int chunk_z = min_chunk_z; chunk_z <= max_chunk_z; chunk_z++) {
            stronghold_generator::BoundingBox chunk_box(
                chunk_x << 4, INT16_MIN, chunk_z << 4,
                (chunk_x << 4) + 15, INT16_MAX, (chunk_z << 4) + 15
            );

            bool first_piece_in_chunk = true;
            for (int i = 0; i < generator.piecesSize - 1; i++) {
                if (chunk_box.intersects(generator.pieces[i].boundingBox)) {
                    first_piece_in_chunk = false;
                    break;
                }
            }
            if (!first_piece_in_chunk) {
                continue;
            }

            out->push_back(CandidateLayout{
                structure_seed,
                (int16_t)stronghold_index,
                (int16_t)start_chunk_x,
                (int16_t)start_chunk_z,
                (int16_t)chunk_x,
                (int16_t)chunk_z
            });
        }
    }
}

static void debug_world_seed(uint64_t world_seed, bool superflat) {
    uint64_t structure_seed = world_seed & ((1ULL << 48) - 1ULL);
    uint32_t high16 = (uint32_t)(world_seed >> 48);
    printf("debug world_seed=%" PRId64 " unsigned=%" PRIu64 "\n", (int64_t)world_seed, world_seed);
    printf("debug structure_seed=%" PRIu64 " high16=%" PRIu32 "\n", structure_seed, high16);

    int fast_x = 0, fast_z = 0;
    int all_x = 0, all_z = 0;
    stronghold_generator::StrongholdGenerator::getFirstPosFast((long long)structure_seed, superflat, fast_x, fast_z);
    stronghold_generator::StrongholdGenerator::getFirstPos((long long)structure_seed, all_x, all_z);
    printf("debug first_pos_fast=[%d,%d] first_pos_allvalid=[%d,%d]\n", fast_x, fast_z, all_x, all_z);

    stronghold_generator::StrongholdGenerator generator;
    generator.generate((long long)structure_seed, fast_x, fast_z);
    stronghold_generator::Piece *portal = generator.portalRoomPiece;
    if (!portal) {
        printf("debug no portal room generated for fast position\n");
    } else {
        int min_chunk_x = portal->getWorldX(4, 9) >> 4;
        int max_chunk_x = portal->getWorldX(6, 11) >> 4;
        if (min_chunk_x > max_chunk_x) std::swap(min_chunk_x, max_chunk_x);
        int min_chunk_z = portal->getWorldZ(4, 9) >> 4;
        int max_chunk_z = portal->getWorldZ(6, 11) >> 4;
        if (min_chunk_z > max_chunk_z) std::swap(min_chunk_z, max_chunk_z);
        printf("debug fast portal_box=[%d,%d,%d,%d,%d,%d] portal_chunks=[%d..%d,%d..%d] pieces=%d\n",
               portal->boundingBox.minX, portal->boundingBox.minY, portal->boundingBox.minZ,
               portal->boundingBox.maxX, portal->boundingBox.maxY, portal->boundingBox.maxZ,
               min_chunk_x, max_chunk_x, min_chunk_z, max_chunk_z, generator.piecesSize);
        for (int chunk_x = min_chunk_x; chunk_x <= max_chunk_x; chunk_x++) {
            for (int chunk_z = min_chunk_z; chunk_z <= max_chunk_z; chunk_z++) {
                stronghold_generator::BoundingBox chunk_box(
                    chunk_x << 4, INT16_MIN, chunk_z << 4,
                    (chunk_x << 4) + 15, INT16_MAX, (chunk_z << 4) + 15);
                bool is_first = true;
                int first_piece = -1;
                for (int i = 0; i < generator.piecesSize - 1; i++) {
                    if (chunk_box.intersects(generator.pieces[i].boundingBox)) {
                        is_first = false;
                        first_piece = i;
                        break;
                    }
                }
                bool eyes_matrix = has_12_eyes(world_seed, chunk_x, chunk_z);
                bool eyes_sequential = has_12_eyes_sequential(world_seed, chunk_x, chunk_z);
                printf("debug fast portal_chunk=[%d,%d] kept_by_first_filter=%s first_intersect_piece=%d eyes12_matrix=%s eyes12_seq=%s\n",
                       chunk_x, chunk_z, is_first ? "true" : "false", first_piece,
                       eyes_matrix ? "true" : "false", eyes_sequential ? "true" : "false");
            }
        }
    }

    std::vector<Layout> site_layouts;
    site_layouts.resize(64);
    uint32_t site_count = generate_layouts(structure_seed, structure_seed + 1, superflat ? 1 : 0, site_layouts.data(), (uint32_t)site_layouts.size());
    printf("debug generate_layouts_count=%" PRIu32 "\n", site_count);
    for (uint32_t i = 0; i < site_count && i < site_layouts.size(); i++) {
        const Layout &layout = site_layouts[i];
        bool eyes_matrix = has_12_eyes(world_seed, layout.portal_chunk_x, layout.portal_chunk_z);
        bool eyes_sequential = has_12_eyes_sequential(world_seed, layout.portal_chunk_x, layout.portal_chunk_z);
        printf("debug generated_layout[%u] start=[%d,%d] portal_chunk=[%d,%d] eyes12_matrix=%s eyes12_seq=%s\n",
               i, layout.start_chunk_x, layout.start_chunk_z, layout.portal_chunk_x, layout.portal_chunk_z,
               eyes_matrix ? "true" : "false", eyes_sequential ? "true" : "false");
    }
}

static void generate_layouts_for_subrange(uint64_t start, uint64_t end, uint32_t strongholds, bool superflat, std::vector<CandidateLayout> *out) {
    out->clear();
    if (start >= end) {
        return;
    }
    if (strongholds == 1) {
        std::vector<Layout> site_layouts;
        site_layouts.resize((size_t)(end - start) * 4 + 1024);
        uint32_t count = generate_layouts(start, end, superflat ? 1 : 0, site_layouts.data(), (uint32_t)site_layouts.size());
        while (count >= site_layouts.size()) {
            site_layouts.resize(site_layouts.size() * 2);
            count = generate_layouts(start, end, superflat ? 1 : 0, site_layouts.data(), (uint32_t)site_layouts.size());
        }
        out->reserve(count);
        for (uint32_t i = 0; i < count; i++) {
            const Layout &layout = site_layouts[i];
            out->push_back(CandidateLayout{
                layout.structure_seed,
                0,
                layout.start_chunk_x,
                layout.start_chunk_z,
                layout.portal_chunk_x,
                layout.portal_chunk_z
            });
        }
        return;
    }

    std::vector<std::pair<int, int>> positions;
    for (uint64_t structure_seed = start; structure_seed < end; structure_seed++) {
        all_valid_stronghold_positions(structure_seed, strongholds, superflat, &positions);
        for (uint32_t i = 0; i < positions.size(); i++) {
            append_layouts_for_stronghold(structure_seed, (int)i, positions[i].first, positions[i].second, out);
        }
    }
}

static void generate_layouts_for_range(uint64_t start, uint64_t end, uint32_t strongholds, bool superflat, uint32_t threads, std::vector<CandidateLayout> *out) {
    out->clear();
    uint64_t span = end > start ? (end - start) : 0;
    if (span == 0) {
        return;
    }
    uint32_t workers = threads > 1 ? threads : 1;
    if (workers == 1 || span < 64) {
        generate_layouts_for_subrange(start, end, strongholds, superflat, out);
        return;
    }
    if ((uint64_t)workers > span) {
        workers = (uint32_t)span;
    }
    std::vector<std::vector<CandidateLayout>> partial(workers);
    std::vector<std::thread> pool;
    pool.reserve(workers);
    for (uint32_t t = 0; t < workers; t++) {
        uint64_t sub_start = start + (span * t) / workers;
        uint64_t sub_end = start + (span * (t + 1)) / workers;
        pool.emplace_back([&, t, sub_start, sub_end]() {
            generate_layouts_for_subrange(sub_start, sub_end, strongholds, superflat, &partial[t]);
        });
    }
    size_t total = 0;
    for (uint32_t t = 0; t < workers; t++) {
        pool[t].join();
        total += partial[t].size();
    }
    out->reserve(total);
    for (uint32_t t = 0; t < workers; t++) {
        out->insert(out->end(), partial[t].begin(), partial[t].end());
    }
}

#ifdef _WIN32
#define MCMACRO_CL_CALL __stdcall
using OpenCLLibHandle = HMODULE;
#else
#define MCMACRO_CL_CALL
using OpenCLLibHandle = void *;
#endif

typedef int32_t cl_int;
typedef uint32_t cl_uint;
typedef uint64_t cl_ulong;
typedef intptr_t cl_context_properties;
typedef struct _cl_platform_id *cl_platform_id;
typedef struct _cl_device_id *cl_device_id;
typedef struct _cl_context *cl_context;
typedef struct _cl_command_queue *cl_command_queue;
typedef struct _cl_mem *cl_mem;
typedef struct _cl_program *cl_program;
typedef struct _cl_kernel *cl_kernel;
typedef uintptr_t cl_device_type;
typedef uintptr_t cl_mem_flags;

#define CL_SUCCESS 0
#define CL_DEVICE_TYPE_GPU (1 << 2)
#define CL_MEM_READ_WRITE (1 << 0)
#define CL_MEM_WRITE_ONLY (1 << 1)
#define CL_MEM_READ_ONLY (1 << 2)
#define CL_MEM_COPY_HOST_PTR (1 << 5)
#define CL_TRUE 1
#define CL_DEVICE_NAME 0x102B
#define CL_PROGRAM_BUILD_LOG 0x1183

typedef cl_int (MCMACRO_CL_CALL *PFN_clGetPlatformIDs)(cl_uint, cl_platform_id *, cl_uint *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clGetDeviceIDs)(cl_platform_id, cl_device_type, cl_uint, cl_device_id *, cl_uint *);
typedef cl_context (MCMACRO_CL_CALL *PFN_clCreateContext)(const cl_context_properties *, cl_uint, const cl_device_id *, void (MCMACRO_CL_CALL *)(const char *, const void *, size_t, void *), void *, cl_int *);
typedef cl_command_queue (MCMACRO_CL_CALL *PFN_clCreateCommandQueue)(cl_context, cl_device_id, cl_ulong, cl_int *);
typedef cl_program (MCMACRO_CL_CALL *PFN_clCreateProgramWithSource)(cl_context, cl_uint, const char **, const size_t *, cl_int *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clBuildProgram)(cl_program, cl_uint, const cl_device_id *, const char *, void (MCMACRO_CL_CALL *)(cl_program, void *), void *);
typedef cl_kernel (MCMACRO_CL_CALL *PFN_clCreateKernel)(cl_program, const char *, cl_int *);
typedef cl_mem (MCMACRO_CL_CALL *PFN_clCreateBuffer)(cl_context, cl_mem_flags, size_t, void *, cl_int *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clSetKernelArg)(cl_kernel, cl_uint, size_t, const void *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clEnqueueNDRangeKernel)(cl_command_queue, cl_kernel, cl_uint, const size_t *, const size_t *, const size_t *, cl_uint, const void *, void *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clEnqueueReadBuffer)(cl_command_queue, cl_mem, cl_uint, size_t, size_t, void *, cl_uint, const void *, void *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clEnqueueWriteBuffer)(cl_command_queue, cl_mem, cl_uint, size_t, size_t, const void *, cl_uint, const void *, void *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clFinish)(cl_command_queue);
typedef cl_int (MCMACRO_CL_CALL *PFN_clReleaseMemObject)(cl_mem);
typedef cl_int (MCMACRO_CL_CALL *PFN_clReleaseKernel)(cl_kernel);
typedef cl_int (MCMACRO_CL_CALL *PFN_clReleaseProgram)(cl_program);
typedef cl_int (MCMACRO_CL_CALL *PFN_clReleaseCommandQueue)(cl_command_queue);
typedef cl_int (MCMACRO_CL_CALL *PFN_clReleaseContext)(cl_context);
typedef cl_int (MCMACRO_CL_CALL *PFN_clGetProgramBuildInfo)(cl_program, cl_device_id, cl_uint, size_t, void *, size_t *);
typedef cl_int (MCMACRO_CL_CALL *PFN_clGetDeviceInfo)(cl_device_id, cl_uint, size_t, void *, size_t *);

struct OpenCLApi {
    OpenCLLibHandle lib = nullptr;
    PFN_clGetPlatformIDs clGetPlatformIDs = nullptr;
    PFN_clGetDeviceIDs clGetDeviceIDs = nullptr;
    PFN_clCreateContext clCreateContext = nullptr;
    PFN_clCreateCommandQueue clCreateCommandQueue = nullptr;
    PFN_clCreateProgramWithSource clCreateProgramWithSource = nullptr;
    PFN_clBuildProgram clBuildProgram = nullptr;
    PFN_clCreateKernel clCreateKernel = nullptr;
    PFN_clCreateBuffer clCreateBuffer = nullptr;
    PFN_clSetKernelArg clSetKernelArg = nullptr;
    PFN_clEnqueueNDRangeKernel clEnqueueNDRangeKernel = nullptr;
    PFN_clEnqueueReadBuffer clEnqueueReadBuffer = nullptr;
    PFN_clEnqueueWriteBuffer clEnqueueWriteBuffer = nullptr;
    PFN_clFinish clFinish = nullptr;
    PFN_clReleaseMemObject clReleaseMemObject = nullptr;
    PFN_clReleaseKernel clReleaseKernel = nullptr;
    PFN_clReleaseProgram clReleaseProgram = nullptr;
    PFN_clReleaseCommandQueue clReleaseCommandQueue = nullptr;
    PFN_clReleaseContext clReleaseContext = nullptr;
    PFN_clGetProgramBuildInfo clGetProgramBuildInfo = nullptr;
    PFN_clGetDeviceInfo clGetDeviceInfo = nullptr;
};

struct OpenCLState {
    OpenCLApi api;
    cl_platform_id platform = nullptr;
    cl_device_id device = nullptr;
    cl_context context = nullptr;
    cl_command_queue queue = nullptr;
    cl_program program = nullptr;
    cl_kernel kernel = nullptr;
    cl_mem skip_buf = nullptr;
    cl_mem hit_buf = nullptr;
    cl_mem count_buf = nullptr;
    cl_mem layout_buf = nullptr;
    size_t layout_buf_capacity = 0;
    uint32_t hit_capacity = 4096;
    bool ready = false;
    char device_name[256] = {0};
};

static void *load_cl_proc(OpenCLApi *api, const char *name) {
#ifdef _WIN32
    return (void *)GetProcAddress(api->lib, name);
#else
    return dlsym(api->lib, name);
#endif
}

static void close_cl_lib(OpenCLLibHandle lib) {
    if (!lib) return;
#ifdef _WIN32
    FreeLibrary(lib);
#else
    dlclose(lib);
#endif
}

static bool load_opencl_api(OpenCLApi *api) {
#ifdef _WIN32
    api->lib = LoadLibraryA("OpenCL.dll");
#else
    api->lib = dlopen("libOpenCL.so.1", RTLD_LAZY);
    if (!api->lib) {
        api->lib = dlopen("libOpenCL.so", RTLD_LAZY);
    }
#endif
    if (!api->lib) {
        return false;
    }
#define LOAD_CL(name) do { api->name = (PFN_##name)load_cl_proc(api, #name); if (!api->name) { close_cl_lib(api->lib); api->lib = nullptr; return false; } } while (0)
    LOAD_CL(clGetPlatformIDs);
    LOAD_CL(clGetDeviceIDs);
    LOAD_CL(clCreateContext);
    LOAD_CL(clCreateCommandQueue);
    LOAD_CL(clCreateProgramWithSource);
    LOAD_CL(clBuildProgram);
    LOAD_CL(clCreateKernel);
    LOAD_CL(clCreateBuffer);
    LOAD_CL(clSetKernelArg);
    LOAD_CL(clEnqueueNDRangeKernel);
    LOAD_CL(clEnqueueReadBuffer);
    LOAD_CL(clEnqueueWriteBuffer);
    LOAD_CL(clFinish);
    LOAD_CL(clReleaseMemObject);
    LOAD_CL(clReleaseKernel);
    LOAD_CL(clReleaseProgram);
    LOAD_CL(clReleaseCommandQueue);
    LOAD_CL(clReleaseContext);
    LOAD_CL(clGetProgramBuildInfo);
    LOAD_CL(clGetDeviceInfo);
#undef LOAD_CL
    return true;
}

static const char *opencl_kernel_source = R"CLC(
typedef struct {
    ulong structure_seed;
    int stronghold_index;
    int start_chunk_x;
    int start_chunk_z;
    int portal_chunk_x;
    int portal_chunk_z;
    int pad0;
    int pad1;
} Layout;

typedef struct {
    ulong world_seed;
    ulong structure_seed;
    uint world_seed_high16;
    int stronghold_index;
    int start_chunk_x;
    int start_chunk_z;
    int portal_chunk_x;
    int portal_chunk_z;
} Hit;

ulong rol64(ulong value, int bits) {
    return (value << bits) | (value >> (64 - bits));
}

ulong mix64(ulong value) {
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9UL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebUL;
    return value ^ (value >> 31);
}

void xrsr_seed(__private ulong *lo, __private ulong *hi, ulong seed) {
    seed ^= 0x6a09e667f3bcc909UL;
    *lo = mix64(seed);
    *hi = mix64(seed + 0x9e3779b97f4a7c15UL);
}

void xrsr_next_state(__private ulong *lo, __private ulong *hi) {
    *hi ^= *lo;
    *lo = rol64(*lo, 49) ^ *hi ^ (*hi << 21);
    *hi = rol64(*hi, 28);
}

ulong xrsr_long(__private ulong *lo, __private ulong *hi) {
    ulong result = rol64(*lo + *hi, 17) + *lo;
    xrsr_next_state(lo, hi);
    return result;
}

ulong next_long_java_style(__private ulong *lo, __private ulong *hi) {
    long high = (long)((int)(xrsr_long(lo, hi) >> 32));
    long low = (long)((int)(xrsr_long(lo, hi) >> 32));
    return (ulong)((high << 32) + low);
}

ulong decoration_seed(ulong world_seed, int chunk_x, int chunk_z) {
    ulong lo, hi;
    xrsr_seed(&lo, &hi, world_seed);
    ulong a = next_long_java_style(&lo, &hi) | 1UL;
    ulong b = next_long_java_style(&lo, &hi) | 1UL;
    long origin_x = ((long)chunk_x) << 4;
    long origin_z = ((long)chunk_z) << 4;
    return ((ulong)origin_x) * a + ((ulong)origin_z) * b ^ world_seed;
}

void apply_skip(__private ulong *lo, __private ulong *hi, __constant ulong2 *skip_nibbles) {
    ulong in_lo = *lo;
    ulong in_hi = *hi;
    ulong out_lo = 0;
    ulong out_hi = 0;
    for (int nib = 0; nib < 16; nib++) {
        ulong2 a = skip_nibbles[(nib << 4) | (int)((in_lo >> (nib * 4)) & 0xFUL)];
        ulong2 b = skip_nibbles[((nib + 16) << 4) | (int)((in_hi >> (nib * 4)) & 0xFUL)];
        out_lo ^= a.x ^ b.x;
        out_hi ^= a.y ^ b.y;
    }
    *lo = out_lo;
    *hi = out_hi;
}

__kernel void filter_12_eye(
    __global const Layout *layouts,
    uint layout_count,
    __constant ulong2 *skip,
    __global Hit *hits,
    __global uint *hit_count,
    uint hit_capacity
) {
    ulong gid = get_global_id(0);
    uint layout_index = (uint)(gid >> 16);
    if (layout_index >= layout_count) {
        return;
    }
    uint high16 = (uint)(gid & 0xffffUL);
    Layout layout = layouts[layout_index];
    ulong world_seed = ((ulong)high16 << 48) | layout.structure_seed;

    ulong lo, hi;
    xrsr_seed(&lo, &hi, decoration_seed(world_seed, layout.portal_chunk_x, layout.portal_chunk_z) + 40019UL);
    apply_skip(&lo, &hi, skip);
    for (int i = 0; i < 12; i++) {
        if ((xrsr_long(&lo, &hi) >> 40) < 0xe66667UL) {
            return;
        }
    }

    uint index = atomic_inc(hit_count);
    if (index < hit_capacity) {
        hits[index].world_seed = world_seed;
        hits[index].structure_seed = layout.structure_seed;
        hits[index].world_seed_high16 = high16;
        hits[index].stronghold_index = layout.stronghold_index;
        hits[index].start_chunk_x = layout.start_chunk_x;
        hits[index].start_chunk_z = layout.start_chunk_z;
        hits[index].portal_chunk_x = layout.portal_chunk_x;
        hits[index].portal_chunk_z = layout.portal_chunk_z;
    }
}
)CLC";

static bool init_opencl(OpenCLState *state, bool verbose) {
    if (!load_opencl_api(&state->api)) {
        if (verbose) fprintf(stderr, "OpenCL loader unavailable.\n");
        return false;
    }

    cl_uint platform_count = 0;
    if (state->api.clGetPlatformIDs(0, nullptr, &platform_count) != CL_SUCCESS || platform_count == 0) {
        if (verbose) fprintf(stderr, "No OpenCL platforms found.\n");
        return false;
    }
    std::vector<cl_platform_id> platforms(platform_count);
    state->api.clGetPlatformIDs(platform_count, platforms.data(), nullptr);

    for (cl_platform_id platform : platforms) {
        cl_uint device_count = 0;
        if (state->api.clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 0, nullptr, &device_count) != CL_SUCCESS || device_count == 0) {
            continue;
        }
        std::vector<cl_device_id> devices(device_count);
        if (state->api.clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, device_count, devices.data(), nullptr) != CL_SUCCESS) {
            continue;
        }
        state->platform = platform;
        state->device = devices[0];
        break;
    }
    if (!state->device) {
        if (verbose) fprintf(stderr, "No OpenCL GPU devices found.\n");
        return false;
    }

    state->api.clGetDeviceInfo(state->device, CL_DEVICE_NAME, sizeof state->device_name, state->device_name, nullptr);

    cl_int err = 0;
    state->context = state->api.clCreateContext(nullptr, 1, &state->device, nullptr, nullptr, &err);
    if (err != CL_SUCCESS || !state->context) {
        if (verbose) fprintf(stderr, "OpenCL context creation failed: %d\n", err);
        return false;
    }
    state->queue = state->api.clCreateCommandQueue(state->context, state->device, 0, &err);
    if (err != CL_SUCCESS || !state->queue) {
        if (verbose) fprintf(stderr, "OpenCL command queue creation failed: %d\n", err);
        return false;
    }

    const char *source = opencl_kernel_source;
    size_t source_len = strlen(source);
    state->program = state->api.clCreateProgramWithSource(state->context, 1, &source, &source_len, &err);
    if (err != CL_SUCCESS || !state->program) {
        if (verbose) fprintf(stderr, "OpenCL program creation failed: %d\n", err);
        return false;
    }
    err = state->api.clBuildProgram(state->program, 1, &state->device, nullptr, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        if (verbose) {
            size_t log_size = 0;
            state->api.clGetProgramBuildInfo(state->program, state->device, CL_PROGRAM_BUILD_LOG, 0, nullptr, &log_size);
            std::vector<char> log(log_size + 1);
            state->api.clGetProgramBuildInfo(state->program, state->device, CL_PROGRAM_BUILD_LOG, log_size, log.data(), nullptr);
            fprintf(stderr, "OpenCL program build failed: %d\n%s\n", err, log.data());
        }
        return false;
    }
    state->kernel = state->api.clCreateKernel(state->program, "filter_12_eye", &err);
    if (err != CL_SUCCESS || !state->kernel) {
        if (verbose) fprintf(stderr, "OpenCL kernel creation failed: %d\n", err);
        return false;
    }

    state->skip_buf = state->api.clCreateBuffer(
        state->context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        sizeof(g_pre_eye_skip_nibbles), (void *)g_pre_eye_skip_nibbles, &err);
    if (err != CL_SUCCESS || !state->skip_buf) {
        if (verbose) fprintf(stderr, "OpenCL skip buffer creation failed: %d\n", err);
        return false;
    }
    state->hit_buf = state->api.clCreateBuffer(
        state->context, CL_MEM_WRITE_ONLY,
        (size_t)state->hit_capacity * sizeof(GpuHit), nullptr, &err);
    if (err != CL_SUCCESS || !state->hit_buf) {
        if (verbose) fprintf(stderr, "OpenCL hit buffer creation failed: %d\n", err);
        return false;
    }
    uint32_t zero = 0;
    state->count_buf = state->api.clCreateBuffer(
        state->context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR,
        sizeof(uint32_t), &zero, &err);
    if (err != CL_SUCCESS || !state->count_buf) {
        if (verbose) fprintf(stderr, "OpenCL count buffer creation failed: %d\n", err);
        return false;
    }

    state->ready = true;
    if (verbose) {
        fprintf(stderr, "OpenCL GPU backend ready: %s\n", state->device_name[0] ? state->device_name : "unknown device");
    }
    return true;
}

static void release_opencl(OpenCLState *state) {
    if (state->layout_buf) state->api.clReleaseMemObject(state->layout_buf);
    if (state->count_buf) state->api.clReleaseMemObject(state->count_buf);
    if (state->hit_buf) state->api.clReleaseMemObject(state->hit_buf);
    if (state->skip_buf) state->api.clReleaseMemObject(state->skip_buf);
    if (state->kernel) state->api.clReleaseKernel(state->kernel);
    if (state->program) state->api.clReleaseProgram(state->program);
    if (state->queue) state->api.clReleaseCommandQueue(state->queue);
    if (state->context) state->api.clReleaseContext(state->context);
    if (state->api.lib) close_cl_lib(state->api.lib);
    *state = OpenCLState{};
}

static bool scan_batch_opencl(OpenCLState *state, const std::vector<CandidateLayout> &layouts, FILE *out, BatchResult *result) {
    result->backend = ScanBackend::OpenCL;
    result->world_seed_tests = (uint64_t)layouts.size() * 65536ULL;
    result->candidates = 0;
    if (layouts.empty()) {
        return true;
    }

    std::vector<GpuLayout> gpu_layouts;
    gpu_layouts.reserve(layouts.size());
    for (const CandidateLayout &layout : layouts) {
        gpu_layouts.push_back(GpuLayout{
            layout.structure_seed,
            layout.stronghold_index,
            layout.start_chunk_x,
            layout.start_chunk_z,
            layout.portal_chunk_x,
            layout.portal_chunk_z,
            0,
            0
        });
    }

    cl_int err = CL_SUCCESS;
    if (gpu_layouts.size() > state->layout_buf_capacity) {
        if (state->layout_buf) {
            state->api.clReleaseMemObject(state->layout_buf);
            state->layout_buf = nullptr;
            state->layout_buf_capacity = 0;
        }
        size_t new_cap = std::max<size_t>(gpu_layouts.size(), state->layout_buf_capacity * 2);
        state->layout_buf = state->api.clCreateBuffer(
            state->context, CL_MEM_READ_ONLY, new_cap * sizeof(GpuLayout), nullptr, &err);
        if (err != CL_SUCCESS || !state->layout_buf) {
            return false;
        }
        state->layout_buf_capacity = new_cap;
    }

    err = state->api.clEnqueueWriteBuffer(
        state->queue, state->layout_buf, CL_TRUE, 0,
        gpu_layouts.size() * sizeof(GpuLayout), gpu_layouts.data(), 0, nullptr, nullptr);
    if (err != CL_SUCCESS) return false;

    uint32_t zero = 0;
    err = state->api.clEnqueueWriteBuffer(
        state->queue, state->count_buf, CL_TRUE, 0,
        sizeof(uint32_t), &zero, 0, nullptr, nullptr);
    if (err != CL_SUCCESS) return false;

    uint32_t layout_count = (uint32_t)gpu_layouts.size();
    uint32_t hit_capacity = state->hit_capacity;
    if (state->api.clSetKernelArg(state->kernel, 0, sizeof(state->layout_buf), &state->layout_buf) != CL_SUCCESS) return false;
    if (state->api.clSetKernelArg(state->kernel, 1, sizeof(layout_count), &layout_count) != CL_SUCCESS) return false;
    if (state->api.clSetKernelArg(state->kernel, 2, sizeof(state->skip_buf), &state->skip_buf) != CL_SUCCESS) return false;
    if (state->api.clSetKernelArg(state->kernel, 3, sizeof(state->hit_buf), &state->hit_buf) != CL_SUCCESS) return false;
    if (state->api.clSetKernelArg(state->kernel, 4, sizeof(state->count_buf), &state->count_buf) != CL_SUCCESS) return false;
    if (state->api.clSetKernelArg(state->kernel, 5, sizeof(hit_capacity), &hit_capacity) != CL_SUCCESS) return false;

    size_t global = gpu_layouts.size() * 65536ULL;
    size_t local = 256;
    size_t rounded = ((global + local - 1) / local) * local;
    err = state->api.clEnqueueNDRangeKernel(state->queue, state->kernel, 1, nullptr, &rounded, &local, 0, nullptr, nullptr);
    if (err != CL_SUCCESS) return false;

    err = state->api.clFinish(state->queue);
    if (err != CL_SUCCESS) return false;

    uint32_t hit_count = 0;
    err = state->api.clEnqueueReadBuffer(state->queue, state->count_buf, CL_TRUE, 0, sizeof(hit_count), &hit_count, 0, nullptr, nullptr);
    if (err != CL_SUCCESS) return false;

    if (hit_count > hit_capacity) {
        fprintf(stderr, "OpenCL hit buffer overflow (%" PRIu32 " > %" PRIu32 "); re-running batch on CPU without duplicate writes.\n",
                hit_count, hit_capacity);
        return false;
    }

    std::vector<GpuHit> hits(hit_count);
    if (hit_count > 0) {
        err = state->api.clEnqueueReadBuffer(state->queue, state->hit_buf, CL_TRUE, 0, (size_t)hit_count * sizeof(GpuHit), hits.data(), 0, nullptr, nullptr);
        if (err != CL_SUCCESS) return false;
    }

    result->candidates = hit_count;
    for (uint32_t i = 0; i < hit_count; i++) {
        const GpuHit &hit = hits[i];
        fprintf(out,
            "{\"kind\":\"mcmacro_12_eye_prefilter_seed\","
            "\"seed\":%" PRId64 ",\"structure_seed\":%" PRIu64 ","
            "\"world_seed_high16\":%" PRIu32 ","
            "\"stronghold_index\":%d,"
            "\"start_chunk\":[%d,%d],\"candidate_chunk\":[%d,%d],"
            "\"pre_eye_rng_rolls\":%d,"
            "\"mode\":\"site_style_stronghold_opencl\","
            "\"verification\":\"requires_direct_vanilla_structure_replay\"}\n",
            (int64_t)hit.world_seed, hit.structure_seed, hit.world_seed_high16, hit.stronghold_index,
            hit.start_chunk_x, hit.start_chunk_z, hit.portal_chunk_x, hit.portal_chunk_z,
            g_pre_eye_rolls);
    }
    fflush(out);
    return true;
}

static void scan_batch_cpu(const std::vector<CandidateLayout> &layouts, uint32_t threads, FILE *out, BatchResult *result) {
    result->backend = ScanBackend::CPU;
    result->world_seed_tests = (uint64_t)layouts.size() * 65536ULL;
    result->candidates = 0;
    if (layouts.empty()) {
        return;
    }

    uint32_t workers = threads > 1 ? threads : 1;
    if (workers > layouts.size()) {
        workers = (uint32_t)layouts.size();
    }

    std::vector<std::vector<GpuHit>> worker_hits(workers);
    auto run_worker = [&](uint32_t worker_id) {
        size_t begin_idx = (layouts.size() * worker_id) / workers;
        size_t end_idx = (layouts.size() * (worker_id + 1)) / workers;
        auto &local_hits = worker_hits[worker_id];
        for (size_t idx = begin_idx; idx < end_idx; idx++) {
            const CandidateLayout &layout = layouts[idx];
            for (uint32_t hi = 0; hi < 65536; hi++) {
                uint64_t world_seed = ((uint64_t)hi << 48) | layout.structure_seed;
                if (!has_12_eyes(world_seed, layout.portal_chunk_x, layout.portal_chunk_z)) {
                    continue;
                }
                local_hits.push_back(GpuHit{
                    world_seed,
                    layout.structure_seed,
                    hi,
                    (int32_t)layout.stronghold_index,
                    (int32_t)layout.start_chunk_x,
                    (int32_t)layout.start_chunk_z,
                    (int32_t)layout.portal_chunk_x,
                    (int32_t)layout.portal_chunk_z
                });
            }
        }
    };

    if (workers == 1) {
        run_worker(0);
    } else {
        std::vector<std::thread> pool;
        pool.reserve(workers);
        for (uint32_t t = 0; t < workers; t++) {
            pool.emplace_back(run_worker, t);
        }
        for (uint32_t t = 0; t < workers; t++) {
            pool[t].join();
        }
    }

    for (const auto &local_hits : worker_hits) {
        for (const GpuHit &hit : local_hits) {
            fprintf(out,
                "{\"kind\":\"mcmacro_12_eye_prefilter_seed\","
                "\"seed\":%" PRId64 ",\"structure_seed\":%" PRIu64 ","
                "\"world_seed_high16\":%" PRIu32 ","
                "\"stronghold_index\":%d,"
                "\"start_chunk\":[%d,%d],\"candidate_chunk\":[%d,%d],"
                "\"pre_eye_rng_rolls\":%d,"
                "\"mode\":\"site_style_stronghold_cpu\","
                "\"verification\":\"requires_direct_vanilla_structure_replay\"}\n",
                (int64_t)hit.world_seed, hit.structure_seed, hit.world_seed_high16, hit.stronghold_index,
                hit.start_chunk_x, hit.start_chunk_z, hit.portal_chunk_x, hit.portal_chunk_z,
                g_pre_eye_rolls);
            result->candidates++;
        }
    }
    if (result->candidates > 0) {
        fflush(out);
    }
}


static void usage() {
    puts("Usage: portal_scan_site.exe --count N [--start-structure-seed N]");
    puts("       [--batch N] [--strongholds N] [--threads N] [--gpu auto|opencl|cpu]");
    puts("       [--out FILE] [--state FILE] [--progress N]");
    puts("       [--max-seconds S] [--stop-candidates N] [--debug-world-seed N] [--reset]");
    puts("");
    puts("Site-style 1.19.3+ / 1.21.x stronghold 12-eye scanner.");
    puts("It generates actual portal-room chunks from 48-bit");
    puts("structure seeds, then tests all 2^16 high world-seed bits for those chunks.");
    puts("Default --strongholds is 1, matching the original site layout path.");
    puts("--strongholds > 1 is experimental until exact later-ring biome relocation is ported.");
    puts("Default --gpu is auto: OpenCL when available, CPU fallback otherwise.");
    puts("--max-seconds and --stop-candidates stop cleanly between batches.");
    puts("Rows are still passed to the MCP-Reborn exact verifier before use.");
}

static uint64_t read_state(const char *path, uint64_t fallback) {
    if (!path) return fallback;
    FILE *f = fopen(path, "rb");
    if (!f) return fallback;
    char line[256];
    uint64_t result = fallback;
    while (fgets(line, sizeof line, f)) {
        char *p = strstr(line, "next_structure_seed=");
        if (p) {
            result = parse_u64(p + strlen("next_structure_seed="));
            break;
        }
    }
    fclose(f);
    return result;
}

static void write_state(const char *path, uint64_t next_structure_seed, const char *out_path) {
    if (!path) return;
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "# MCMacro site-style 12-eye checkpoint\n");
    fprintf(f, "next_structure_seed=%" PRIu64 "\n", next_structure_seed);
    fprintf(f, "out=%s\n", out_path ? out_path : "");
    fclose(f);
}

static int parse_options(int argc, char **argv, Options *opt) {
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help") || !strcmp(arg, "-h")) {
            usage();
            exit(0);
        } else if ((!strcmp(arg, "--start") || !strcmp(arg, "--start-structure-seed")) && i + 1 < argc) {
            opt->start_structure_seed = parse_u64(argv[++i]);
        } else if (!strcmp(arg, "--count") && i + 1 < argc) {
            opt->count = parse_u64(argv[++i]);
        } else if (!strcmp(arg, "--progress") && i + 1 < argc) {
            opt->progress = parse_u64(argv[++i]);
        } else if (!strcmp(arg, "--batch") && i + 1 < argc) {
            opt->batch = std::max(1U, parse_u32(argv[++i]));
        } else if (!strcmp(arg, "--strongholds") && i + 1 < argc) {
            opt->strongholds = std::max(1U, std::min(128U, parse_u32(argv[++i])));
        } else if (!strcmp(arg, "--threads") && i + 1 < argc) {
            opt->threads = std::max(1U, parse_u32(argv[++i]));
        } else if (!strcmp(arg, "--gpu") && i + 1 < argc) {
            opt->gpu_mode = argv[++i];
        } else if (!strcmp(arg, "--out") && i + 1 < argc) {
            opt->out_path = argv[++i];
        } else if (!strcmp(arg, "--state") && i + 1 < argc) {
            opt->state_path = argv[++i];
        } else if (!strcmp(arg, "--max-seconds") && i + 1 < argc) {
            opt->max_seconds = std::max(0.0, strtod(argv[++i], nullptr));
        } else if (!strcmp(arg, "--stop-candidates") && i + 1 < argc) {
            opt->stop_candidates = parse_u64(argv[++i]);
        } else if (!strcmp(arg, "--debug-world-seed") && i + 1 < argc) {
            opt->debug_world_seed = parse_u64(argv[++i]);
            opt->debug_world_seed_set = true;
        } else if (!strcmp(arg, "--reset")) {
            opt->reset = true;
        } else if (!strcmp(arg, "--superflat")) {
            opt->superflat = true;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", arg);
            return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    Options opt;
    if (parse_options(argc, argv, &opt) != 0) {
        usage();
        return 2;
    }

    std::string default_state;
    if (!opt.state_path) {
        default_state = std::string(opt.out_path) + ".state";
        opt.state_path = default_state.c_str();
    }
    if (!opt.reset) {
        opt.start_structure_seed = read_state(opt.state_path, opt.start_structure_seed);
    }

    g_pre_eye_rolls = portal_room_pre_eye_roll_count();
    matrix_skip(&g_pre_eye_skip, g_pre_eye_rolls);
    build_skip_nibble_table(&g_pre_eye_skip, g_pre_eye_skip_nibbles);

    if (opt.threads == 0) {
        uint32_t hw = std::thread::hardware_concurrency();
        opt.threads = hw > 0 ? hw : 1;
    }

    if (opt.debug_world_seed_set) {
        debug_world_seed(opt.debug_world_seed, opt.superflat);
        return 0;
    }

    bool want_opencl = strcmp(opt.gpu_mode, "cpu") != 0;
    bool require_opencl = strcmp(opt.gpu_mode, "opencl") == 0;
    bool use_opencl = false;
    OpenCLState opencl;
    if (want_opencl) {
        use_opencl = init_opencl(&opencl, true);
        if (!use_opencl) {
            release_opencl(&opencl);
            if (require_opencl) {
                fprintf(stderr, "OpenCL was requested but could not be initialized.\n");
                return 1;
            }
            fprintf(stderr, "Falling back to CPU scanner (%u thread%s).\n",
                    opt.threads, opt.threads == 1 ? "" : "s");
        }
    }

    FILE *out = fopen(opt.out_path, opt.reset ? "wb" : "ab");
    if (!out) {
        fprintf(stderr, "Could not open output %s: %s\n", opt.out_path, strerror(errno));
        return 1;
    }

    auto begin = std::chrono::steady_clock::now();
    fprintf(out,
        "{\"kind\":\"mcmacro_12_eye_prefilter_header\",\"mode\":\"site_style_stronghold\","
        "\"minecraft\":\"1.19.3_plus_1.21.x\",\"start_structure_seed\":%" PRIu64 ","
        "\"count\":%" PRIu64 ",\"batch\":%" PRIu32 ",\"strongholds_checked_per_structure_seed\":%" PRIu32 ","
        "\"gpu_mode\":\"%s\",\"active_backend\":\"%s\","
        "\"max_seconds\":%.6f,\"stop_candidates\":%" PRIu64 ","
        "\"search_space\":\"48_bit_structure_seed_plus_16_high_world_seed_bits\","
        "\"scope\":\"%s\","
        "\"rng\":\"xoroshiro_1_19_3_plus\",\"pre_eye_rng_rolls\":%d,"
        "\"verification\":\"requires_direct_vanilla_structure_replay\"}\n",
        opt.start_structure_seed, opt.count, opt.batch, opt.strongholds,
        opt.gpu_mode, use_opencl ? "opencl" : "cpu",
        opt.max_seconds, opt.stop_candidates,
        opt.strongholds == 1 ? "first_stronghold_site_layout" : "first_n_experimental_all_valid_relocation_layouts",
        g_pre_eye_rolls);
    fflush(out);

    uint64_t candidates = 0;
    uint64_t layouts_total = 0;
    uint64_t world_seed_tests = 0;
    uint64_t gpu_batches = 0;
    uint64_t cpu_batches = 0;
    uint64_t scanned = 0;
    const char *stop_reason = "count_exhausted";
    std::vector<CandidateLayout> layouts;

    while (scanned < opt.count) {
        uint64_t step64 = std::min<uint64_t>(opt.batch, opt.count - scanned);
        uint64_t start = opt.start_structure_seed + scanned;
        uint64_t end = start + step64;
        generate_layouts_for_range(start, end, opt.strongholds, opt.superflat, opt.threads, &layouts);
        uint32_t layout_count = (uint32_t)layouts.size();

        layouts_total += layout_count;

        BatchResult batch_result;
        if (use_opencl) {
            if (scan_batch_opencl(&opencl, layouts, out, &batch_result)) {
                gpu_batches++;
            } else {
                fprintf(stderr, "OpenCL batch failed; falling back to CPU for this batch.\n");
                scan_batch_cpu(layouts, opt.threads, out, &batch_result);
                cpu_batches++;
            }
        } else {
            scan_batch_cpu(layouts, opt.threads, out, &batch_result);
            cpu_batches++;
        }
        world_seed_tests += batch_result.world_seed_tests;
        candidates += batch_result.candidates;

        scanned += step64;
        write_state(opt.state_path, opt.start_structure_seed + scanned, opt.out_path);
        if (opt.progress > 0 && scanned % opt.progress == 0) {
            auto now = std::chrono::steady_clock::now();
            double elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(now - begin).count();
            double structure_rate = elapsed > 0.0 ? (double)scanned / elapsed : 0.0;
            double world_rate = elapsed > 0.0 ? (double)world_seed_tests / elapsed : 0.0;
            printf("site-style scan: %" PRIu64 " / %" PRIu64 " structure seeds, next %" PRIu64
                   ", layouts %" PRIu64 ", candidates %" PRIu64
                   ", %.2f structure seeds/sec, %.2f world seeds/sec, backend %s\n",
                   scanned, opt.count, opt.start_structure_seed + scanned,
                   layouts_total, candidates, structure_rate, world_rate,
                   use_opencl ? "opencl" : "cpu");
        }

        auto after_batch = std::chrono::steady_clock::now();
        double elapsed_after_batch = std::chrono::duration_cast<std::chrono::duration<double>>(after_batch - begin).count();
        if (opt.stop_candidates > 0 && candidates >= opt.stop_candidates) {
            stop_reason = "candidate_limit";
            break;
        }
        if (opt.max_seconds > 0.0 && elapsed_after_batch >= opt.max_seconds) {
            stop_reason = "realtime_limit";
            break;
        }
    }

    auto done = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(done - begin).count();
    fprintf(out,
        "{\"kind\":\"mcmacro_12_eye_prefilter_summary\",\"mode\":\"site_style_stronghold\","
        "\"structure_seeds_scanned\":%" PRIu64 ",\"requested_structure_seeds\":%" PRIu64 ","
        "\"next_structure_seed\":%" PRIu64 ",\"stop_reason\":\"%s\","
        "\"strongholds_checked_per_structure_seed\":%" PRIu32 ","
        "\"active_backend\":\"%s\",\"gpu_batches\":%" PRIu64 ",\"cpu_batches\":%" PRIu64 ","
        "\"layouts_tested\":%" PRIu64 ",\"world_seed_tests\":%" PRIu64 ","
        "\"candidate_count\":%" PRIu64 ",\"elapsed_seconds\":%.6f}\n",
        scanned, opt.count, opt.start_structure_seed + scanned, stop_reason, opt.strongholds,
        use_opencl ? "opencl" : "cpu", gpu_batches, cpu_batches,
        layouts_total, world_seed_tests, candidates, elapsed);
    fclose(out);

    if (use_opencl) {
        release_opencl(&opencl);
    }

    printf("site-style prefilter complete: %" PRIu64 " / %" PRIu64 " structure seeds, %" PRIu64
           " layouts, %" PRIu64 " world-seed tests, %" PRIu64 " candidates, %.3fs, stop reason %s\n",
           scanned, opt.count, layouts_total, world_seed_tests, candidates, elapsed, stop_reason);
    return 0;
}
