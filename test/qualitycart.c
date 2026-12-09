/*
 * qualitycart -- fixture for the Graphics Quality core option in
 * test/run-tests.sh: a 64x64 GL cart that shows the preferred_quality its
 * wc_init read (wasmcart SPEC.md, "wc_host_info_t").
 *
 * Built twice by test/run-tests.sh with wasi-sdk (there is no libc):
 *   qualitycart.wasm         sets WC_FLAG_HOST_QUALITY (1 << 8) with a 28-byte
 *                            host info. Every frame clears to the quality
 *                            wc_init read: 0 grey (222222), 1 red (ff2222),
 *                            2 orange (ffaa22), 3 green (22ff22), 4 blue
 *                            (2222ff), 5 white (ffffff), anything else black
 *   qualitycart_legacy.wasm  -DLEGACY: a cart from before the field, 24-byte
 *                            host info (WC_FLAG_HOST_THREADS only) with a
 *                            sentinel word right after it. Green while the
 *                            sentinel is intact, red once the host wrote it
 */
typedef unsigned int u32;

#define EXPORT(n) __attribute__((export_name(n)))
#define GLIMPORT(n) __attribute__((import_module("gl"), import_name(n)))

GLIMPORT("glClear") void glClear(u32 mask);
GLIMPORT("glClearColor") void glClearColor(float r, float g, float b, float a);
GLIMPORT("glViewport") void glViewport(int x, int y, int w, int h);
GLIMPORT("glBindFramebuffer") void glBindFramebuffer(u32 target, u32 fb);

#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_BUFFER_BIT 0x4000
#define WC_FLAG_HOST_THREADS (1u << 7)
#define WC_FLAG_HOST_QUALITY (1u << 8)

static struct {
    u32 version, width, height, fb_ptr, audio_ptr, audio_cap, audio_write_ptr,
        input_ptr, save_ptr, save_size, time_ptr, host_info_ptr, flags,
        audio_sample_rate, pointer_ptr, keys_ptr, gpu_api, wheel_ptr;
} info;
#ifdef LEGACY
/* preferred_width, preferred_height, reserved, audio_sample_rate, flags,
 * hardware_threads; then the cart's own word */
static struct { u32 host_info[6]; u32 sentinel; } mem = { { 0 }, 0x5e771e15u };
#define HOST_INFO_PTR ((u32)mem.host_info)
#define FLAGS WC_FLAG_HOST_THREADS
#else
static struct { u32 preferred_width, preferred_height, reserved, audio_sample_rate, flags,
                hardware_threads, preferred_quality; } host_info;
#define HOST_INFO_PTR ((u32)&host_info)
#define FLAGS (WC_FLAG_HOST_THREADS | WC_FLAG_HOST_QUALITY)
#endif
static u32 pads[4 * 8];
static u32 time_info[8];
static u32 shown;

EXPORT("wc_get_info") u32 wc_get_info(void) {
    info.version = 4;
    info.width = 64;
    info.height = 64;
    info.input_ptr = (u32)pads;
    info.time_ptr = (u32)time_info;
    info.host_info_ptr = HOST_INFO_PTR;
    info.flags = FLAGS;
    info.gpu_api = 1;
    return (u32)&info;
}

EXPORT("wc_init") void wc_init(void) {
#ifdef LEGACY
    shown = mem.sentinel == 0x5e771e15u ? 3 : 1;   /* green intact, red overwritten */
#else
    shown = host_info.preferred_quality;
#endif
}

EXPORT("wc_render") void wc_render(void) {
    static const float colour[7][3] = {
        { 0.133f, 0.133f, 0.133f }, { 1, 0.133f, 0.133f }, { 1, 0.667f, 0.133f }, { 0.133f, 1, 0.133f },
        { 0.133f, 0.133f, 1 }, { 1, 1, 1 }, { 0, 0, 0 } };
    const float* c = colour[shown < 6 ? shown : 6];
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, (int)info.width, (int)info.height);
    glClearColor(c[0], c[1], c[2], 1);
    glClear(GL_COLOR_BUFFER_BIT);
}
