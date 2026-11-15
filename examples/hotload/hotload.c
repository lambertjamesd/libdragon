/**
 * DFS hot reload example.
 *
 * Run with:   UNFLoader -r hotload.z64 -dfs filesystem
 * then edit a file in assets/ and run "make assets".
 *
 * The game checks for changed files once per frame, at a point of its
 * choosing, and reloads the assets it cares about.
 */
#include <libdragon.h>
#include <malloc.h>

#define FONT_ID 1

static sprite_t *logo;
static char *message;
static int reload_count;

static void load_logo(void)
{
    if (logo) sprite_free(logo);
    logo = sprite_load("rom:/n64brew.sprite");
}

static void load_message(void)
{
    free(message);
    int size;
    char *data = asset_load("rom:/message.txt", &size);
    // Make it a NUL terminated string
    message = realloc(data, size + 1);
    message[size] = 0;
}

static void process_hotload(void)
{
    // Receive pending updates from USB. Files are redirected immediately,
    // but what's already in RAM stays as it is until we reload it.
    dfs_hotload_poll();

    if (dfs_hotload_num_changed() == 0)
        return;

    for (int i = 0; i < dfs_hotload_num_changed(); i++)
        debugf("changed: %s\n", dfs_hotload_get_changed(i));

    if (dfs_hotload_is_changed("rom:/n64brew.sprite")) {
        rspq_wait();  // the RDP may still be drawing the old sprite
        load_logo();
    }
    if (dfs_hotload_is_changed("rom:/message.txt"))
        load_message();

    reload_count++;

    // Done: anything that changes from now on shows up in the next poll
    dfs_hotload_clear_changed();
}

int main(void)
{
    debug_init_usblog();
    debug_init_emulog();

    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_RESAMPLE);
    dfs_init(DFS_DEFAULT_LOCATION);
    rdpq_init();
    rdpq_text_register_font(FONT_ID, rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO));

    load_logo();
    load_message();

    while (1) {
        process_hotload();

        surface_t *disp = display_get();
        rdpq_attach_clear(disp, NULL);

        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        rdpq_sprite_blit(logo, (320 - logo->width) / 2, 40, NULL);

        rdpq_text_printf(&(rdpq_textparms_t){ .width = 300, .wrap = WRAP_WORD },
            FONT_ID, 10, 160, "%s", message);
        rdpq_text_printf(NULL, FONT_ID, 10, 225, "Hot reloads: %d", reload_count);

        rdpq_detach_show();
    }
}
