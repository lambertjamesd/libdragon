/**
 * @file dfs_hotload.c
 * @brief DFS hot reload: receive file updates from UNFLoader over USB
 * @ingroup dfs
 *
 * UNFLoader (`-dfs <folder>`) writes changed files into free ROM space and
 * then sends a #DATATYPE_HOTLOAD packet with this payload (big endian):
 *
 *   u32     PI address of the new copy (0x10000000 based)
 *   u32     size in bytes
 *   char[]  path relative to the DFS root, NUL terminated
 *
 * The actual redirection happens in #dfs_hotload_update (dragonfs.c).
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "dragonfs.h"
#include "debug.h"
#include "usb.h"

/** @brief Size of the fixed part of a hotload packet (address + size) */
#define HOTLOAD_HEADER_SIZE     8
/** @brief Maximum hotload packet we accept (header + path) */
#define HOTLOAD_MAX_PACKET      512

/** @brief Read a big endian u32 */
static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/**
 * @brief Read and apply a hotload packet
 * @return -1 if not a hotload packet (nothing read), 0 if read but not applied, 1 if applied
 */
static int handle_packet(uint32_t usb_header)
{
    if (USBHEADER_GETTYPE(usb_header) != DATATYPE_HOTLOAD)
        return -1;

    int size = USBHEADER_GETSIZE(usb_header);
    if (size <= HOTLOAD_HEADER_SIZE || size > HOTLOAD_MAX_PACKET) {
        debugf("hotload: invalid packet size %d, ignored\n", size);
        usb_purge();
        return 0;
    }

    uint8_t buf[HOTLOAD_MAX_PACKET+1];
    usb_read(buf, size);
    buf[size] = 0;  // make sure the path is NUL terminated

    uint32_t romaddr = read_be32(buf + 0);
    uint32_t filesize = read_be32(buf + 4);
    const char *path = (const char *)buf + HOTLOAD_HEADER_SIZE;

    int ret = dfs_hotload_update(path, romaddr, filesize);
    if (ret == DFS_ESUCCESS) {
        debugf("hotload: %s (%lu bytes at 0x%08lX)\n", path, filesize, romaddr);
        return 1;
    }
    if (ret != DFS_ENOFILE)  // DFS_ENOFILE already logged
        debugf("hotload: cannot update '%s': %s\n", path, dfs_strerror(ret));
    return 0;
}

bool dfs_hotload_handle(uint32_t usb_header)
{
    return handle_packet(usb_header) >= 0;
}

int dfs_hotload_poll(void)
{
    // Only SC64 can write ROM while the game runs, so only there UNFLoader
    // can send hotload packets. On other carts, keep the existing behavior
    // (in particular, don't consume incoming USB data).
    if (usb_getcart() != CART_SC64)
        return 0;

    int applied = 0;
    uint32_t header;
    while ((header = usb_poll()) != 0) {
        int ret = handle_packet(header);
        if (ret < 0) {
            // Unread incoming data blocks usb_write (and so USB logging),
            // so drop anything we don't understand.
            usb_purge();
        } else {
            applied += ret;
        }
    }
    return applied;
}
