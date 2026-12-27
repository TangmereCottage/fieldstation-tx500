// Compile the shim here so the bounded cache and time-index normalization can
// be exercised without adding test-only functions to the production API.
#include "../Sources/cft8/shim/tx500_ft8_shim.c"

#include <stdio.h>
#include <limits.h>
#include <math.h>
#include <unistd.h>

static void check(bool condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(1);
    }
}

static void test_time_indices(void) {
    ftx_candidate_t candidate = {0};
    set_candidate_time_index(&candidate, -1, FT8808_TIME_OSR);
    check(candidate.time_offset == -1 && candidate.time_sub == 3,
          "negative sub-bin index uses floor division");
    set_candidate_time_index(&candidate, -39, FT8808_TIME_OSR);
    check(candidate.time_offset == -10 && candidate.time_sub == 1,
          "earliest search offsets remain normalized");
}

static void test_callsign_cache(void) {
    char found[12] = {0};
    hashtable_init();
    hashtable_add("A1AAA", 0);
    hashtable_add("B2BBB", 256u << 12); // Same old table bucket, different hash.
    g_callsign_cache[0].age = CALLSIGN_MAX_AGE_DECODES;
    hashtable_cleanup();
    check(g_callsign_cache_count == 1, "expired entry is removed");
    check(hashtable_lookup(FTX_CALLSIGN_HASH_22_BITS, 256u << 12, found) &&
          strcmp(found, "B2BBB") == 0,
          "removing one entry does not hide another");

    hashtable_init();
    hashtable_add("C3CCC", (0x155u << 12) | 1u);
    hashtable_add("D4DDD", (0x155u << 12) | 2u);
    check(!hashtable_lookup(FTX_CALLSIGN_HASH_10_BITS, 0x155u, found) && found[0] == '\0',
          "ambiguous short hash cannot select the wrong station");

    hashtable_init();
    hashtable_add("E5EEE", 42);
    for (int i = 0; i < CALLSIGN_MAX_AGE_DECODES; ++i) hashtable_cleanup();
    check(hashtable_lookup(FTX_CALLSIGN_HASH_22_BITS, 42, found),
          "recent callsign survives ten subsequent decodes");
    hashtable_cleanup();
    check(!hashtable_lookup(FTX_CALLSIGN_HASH_22_BITS, 42, found),
          "old callsign expires");

    hashtable_init();
    for (unsigned i = 0; i < 400; ++i) {
        char call[12];
        snprintf(call, sizeof(call), "A%04u", i);
        hashtable_add(call, i);
    }
    check(g_callsign_cache_count == CALLSIGN_CACHE_CAPACITY,
          "cache remains bounded under dense traffic");
    check(hashtable_lookup(FTX_CALLSIGN_HASH_22_BITS, 399, found) &&
          strcmp(found, "A0399") == 0,
          "new callsign remains available when the cache is full");
}

static void test_noise_decode(void) {
    const int count = 180000;
    float *samples = malloc((size_t)count * sizeof(*samples));
    check(samples != NULL, "noise buffer allocated");
    uint32_t rng = 0x19830623u;
    for (int i = 0; i < count; ++i) {
        rng = rng * 1664525u + 1013904223u;
        samples[i] = ((int)(rng >> 16) - 32768) / 3276800.0f;
    }
    ft8808_decoded_t out[100];
    int decoded = ft8808_decode_samples(samples, count, 12000, FT8808_PROTOCOL_FT8, out, 100);
    check(decoded >= 0, "noisy receive block decodes without a memory error");
    free(samples);
}

static void test_malformed_wav(void) {
    char path[] = "/tmp/tx500-wav-safety.XXXXXX";
    int fd = mkstemp(path);
    check(fd >= 0, "temporary WAV fixture created");
    float samples[8] = {0};
    int count = 8, rate = 0;
    check(write(fd, "RIFF", 4) == 4, "truncated WAV fixture written");
    close(fd);
    check(load_wav(samples, &count, &rate, path) < 0,
          "truncated WAV header rejected");

    // Valid 44-byte header claiming 20 bytes of audio, with no audio data.
    unsigned char header[44] = {
        'R','I','F','F', 56,0,0,0, 'W','A','V','E',
        'f','m','t',' ', 16,0,0,0, 1,0, 1,0,
        0xe0,0x2e,0,0, 0xc0,0x5d,0,0, 2,0, 16,0,
        'd','a','t','a', 20,0,0,0
    };
    FILE *f = fopen(path, "wb");
    check(f != NULL && fwrite(header, 1, sizeof header, f) == sizeof header,
          "oversized WAV header written");
    fclose(f);
    check(load_wav(samples, &count, &rate, path) == -4,
          "WAV exceeding caller buffer rejected before reading");
    count = 10;
    check(load_wav(samples, &count, &rate, path) < 0,
          "WAV with truncated audio rejected");
    unlink(path);
}

static void test_synthesis_bounds(void) {
    unsigned char tones[FT8_NN] = {0};
    float sample = 0;
    check(ft8808_synthesize(tones, INT_MAX, 1500, FT8808_PROTOCOL_FT8,
                            12000, &sample, 1) < 0,
          "oversized tone count rejected");
    check(ft8808_synthesize(tones, FT8_NN, 1500, FT8808_PROTOCOL_FT8,
                            INT_MAX, &sample, 1) < 0,
          "oversized sample rate rejected");
    check(ft8808_synthesize(tones, FT8_NN, NAN, FT8808_PROTOCOL_FT8,
                            12000, &sample, 1) < 0,
          "nonfinite tone frequency rejected");
    check(ft8808_synthesize(tones, FT8_NN, 1500, FT8808_PROTOCOL_FT8,
                            12000, &sample, 1) < 0,
          "undersized output buffer rejected");
}

static void *decode_in_parallel(void *context) {
    const float *samples = context;
    for (int i = 0; i < 2; ++i) {
        ft8808_decoded_t out[10];
        int decoded = ft8808_decode_samples(samples, 180000, 12000,
                                             FT8808_PROTOCOL_FT8, out, 10);
        if (decoded < 0) return (void *)1;
    }
    return NULL;
}

static void test_parallel_decodes(void) {
    float *silence = calloc(180000, sizeof(*silence));
    check(silence != NULL, "parallel receive buffer allocated");
    pthread_t threads[4];
    for (size_t i = 0; i < 4; ++i)
        check(pthread_create(&threads[i], NULL, decode_in_parallel, silence) == 0,
              "parallel decoder thread started");
    for (size_t i = 0; i < 4; ++i) {
        void *result = NULL;
        check(pthread_join(threads[i], &result) == 0 && result == NULL,
              "parallel decodes completed safely");
    }
    free(silence);
}

static void test_two_slot_hash(void) {
    // The second message is a report, which FT8 sends with the non-standard
    // callsign hashed. (A sign-off such as RR73 from that station now goes out
    // with its callsign in full: see test_nonstandard_own_callsign.)
    const char *messages[] = {"CQ PJ4/K1ABC", "EP2AES PJ4/K1ABC -05"};
    const char *expected[] = {"CQ PJ4/K1ABC", "EP2AES <PJ4/K1ABC> -05"};
    hashtable_init();
    for (int slot = 0; slot < 2; ++slot) {
        unsigned char tones[FT8808_MAX_TONES];
        int n = ft8808_encode_message(messages[slot], FT8808_PROTOCOL_FT8,
                                      tones, FT8808_MAX_TONES);
        check(n == 79, "FT8 message encoded");
        float *samples = calloc(180000, sizeof(*samples));
        check(samples != NULL, "slot buffer allocated");
        int written = ft8808_synthesize(tones, n, 1500.0f, FT8808_PROTOCOL_FT8,
                                        12000, samples + 6000, 174000);
        check(written > 0, "FT8 audio synthesized");
        ft8808_decoded_t out[10];
        int decoded = ft8808_decode_samples(samples, 180000, 12000,
                                             FT8808_PROTOCOL_FT8, out, 10);
        bool matched = false;
        for (int i = 0; i < decoded; ++i) {
            if (strcmp(out[i].text, expected[slot]) == 0) matched = true;
        }
        check(matched, "hashed callsign resolves across receive slots");
        free(samples);
    }
}

// Encodes a message as the app would send it, and returns what a receiver decodes.
static const char *heard(const char *sent) {
    static char text[40];
    unsigned char tones[FT8808_MAX_TONES];
    text[0] = '\0';
    int n = ft8808_encode_message(sent, FT8808_PROTOCOL_FT8, tones, FT8808_MAX_TONES);
    if (n != 79) return "(not encoded)";
    float *samples = calloc(180000, sizeof(*samples));
    check(samples != NULL, "slot buffer allocated");
    check(ft8808_synthesize(tones, n, 1500.0f, FT8808_PROTOCOL_FT8, 12000, samples + 6000, 174000) > 0,
          "FT8 audio synthesized");
    ft8808_decoded_t out[10];
    int decoded = ft8808_decode_samples(samples, 180000, 12000, FT8808_PROTOCOL_FT8, out, 10);
    free(samples);
    if (decoded < 1) return "(not decoded)";
    snprintf(text, sizeof(text), "%s", out[0].text);
    return text;
}

static void expect_heard(const char *sent, const char *expected, const char *what) {
    const char *got = heard(sent);
    if (strcmp(got, expected) != 0) {
        fprintf(stderr, "FAIL: %s\n  sent      %s\n  expected  %s\n  decoded   %s\n", what, sent, expected, got);
        exit(1);
    }
}

// A station whose own callsign is not a standard one, such as K1ABC/AG (a
// licensee waiting for an upgrade to appear in the FCC database), must still
// be identifiable on the air, and must recognise the replies it gets.
static void test_nonstandard_own_callsign(void) {
    hashtable_init();
    ft8808_set_own_callsign("k1abc/ag");

    // The station we will call is heard first, so its callsign is known here.
    expect_heard("CQ W9XYZ EN37", "CQ W9XYZ EN37", "a standard CQ is unchanged");
    expect_heard("CQ K1ABC/AG CM87", "CQ K1ABC/AG", "our CQ carries our callsign in full, without the grid");

    // Our side of a contact. The call, the sign-off and the 73 carry our
    // callsign in full; before this they carried only a hash of it.
    expect_heard("W9XYZ K1ABC/AG CM87", "<W9XYZ> K1ABC/AG", "our call to a station carries our callsign in full");
    expect_heard("W9XYZ K1ABC/AG", "<W9XYZ> K1ABC/AG", "the same with no grid given");
    expect_heard("W9XYZ K1ABC/AG -10", "W9XYZ <K1ABC/AG> -10", "a report stays a standard message");
    expect_heard("W9XYZ K1ABC/AG R-10", "W9XYZ <K1ABC/AG> R-10", "a roger-report stays a standard message");
    expect_heard("W9XYZ K1ABC/AG RR73", "<W9XYZ> K1ABC/AG RR73", "our RR73 carries our callsign in full");
    expect_heard("W9XYZ K1ABC/AG 73", "<W9XYZ> K1ABC/AG 73", "our 73 carries our callsign in full");

    // The other side, as WSJT-X sends it: our callsign arrives as a hash. Let
    // more receive slots pass than the callsign cache remembers, to show that
    // our own callsign is known without anyone having sent it.
    float *silence = calloc(180000, sizeof(*silence));
    check(silence != NULL, "silent slot allocated");
    ft8808_decoded_t none[4];
    for (int slot = 0; slot < CALLSIGN_MAX_AGE_DECODES + 3; ++slot)
        (void)ft8808_decode_samples(silence, 180000, 12000, FT8808_PROTOCOL_FT8, none, 4);
    free(silence);
    expect_heard("K1ABC/AG W9XYZ", "<K1ABC/AG> W9XYZ", "an answer to our CQ is read as addressed to us");
    expect_heard("K1ABC/AG W9XYZ -07", "<K1ABC/AG> W9XYZ -07", "a report to us is read as addressed to us");
    expect_heard("K1ABC/AG W9XYZ R-07", "<K1ABC/AG> W9XYZ R-07", "a roger-report to us is read as addressed to us");

    // Standard callsigns go out exactly as before.
    expect_heard("W9XYZ K1ABC FN42", "W9XYZ K1ABC FN42", "a standard call is unchanged");
    expect_heard("W9XYZ K1ABC/P RR73", "W9XYZ K1ABC/P RR73", "a /P callsign is still a standard one");
    expect_heard("W9XYZ K1ABC 73", "W9XYZ K1ABC 73", "a standard 73 is unchanged");

    // Without our callsign, the same answer cannot be read: this is what the app did before.
    ft8808_set_own_callsign(NULL);
    silence = calloc(180000, sizeof(*silence));
    check(silence != NULL, "silent slot allocated");
    for (int slot = 0; slot < CALLSIGN_MAX_AGE_DECODES + 3; ++slot)
        (void)ft8808_decode_samples(silence, 180000, 12000, FT8808_PROTOCOL_FT8, none, 4);
    free(silence);
    expect_heard("K1ABC/AG W9XYZ -07", "<...> W9XYZ -07", "with no own callsign set, a hashed answer stays unread");
}

int main(void) {
    test_time_indices();
    test_callsign_cache();
    test_noise_decode();
    test_malformed_wav();
    test_synthesis_bounds();
    test_two_slot_hash();
    test_nonstandard_own_callsign();
    test_parallel_decodes();
    puts("FT8 decoder safety tests passed");
    return 0;
}
