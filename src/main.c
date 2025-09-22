#include <sys/mman.h>
#include <sys/errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include "acpi.h"

#define RSDP_ID "RSD PTR "
#define RSDP_IDLEN (sizeof(RSDP_ID) - 1)

#define RSDP_WIN_ALIGN 16
#define RSDP_WIN_START 0x000E0000
#define RSDP_WIN_END   0x000FFFFF
#define RSDP_WIN_LEN   (RSDP_WIN_END - RSDP_WIN_START)

/*
 * Grab a window into physical memory
 *
 * @off: Offset of window to get
 * @len: Length of window to get
 *
 * Returns a mapped window into physical memory.
 */
static void *
get_window(off_t off, size_t len)
{
    void *ptr;
    int fd;

    fd = open("/dev/mem", O_RDONLY);
    if (fd < 0) {
        perror("/dev/mem");
        return NULL;
    }

    ptr = mmap(
        NULL,
        len,
        PROT_READ,
        MAP_PRIVATE,
        fd,
        off
    );

    if (ptr == NULL) {
        perror("mmap");
    }
    return ptr;
}

/*
 * Get a copy of the ACPI root system descriptor
 * pointer
 *
 * @res: Result is written here
 *
 * Returns zero on success, otherwise a less than
 * zero value
 */
int
get_acpi_rsdp(struct acpi_rsdp *res)
{
    char *p;

    if (res == NULL) {
        return -EINVAL;
    }

    /* Get the RSDP window */
    p = get_window(RSDP_WIN_START, RSDP_WIN_LEN);
    if (p == NULL) {
        return -1;
    }

    /* Now scan for the RSDP */
    for (int i = 0; i < RSDP_WIN_LEN; i += RSDP_WIN_ALIGN) {
        if (memcmp(&p[i], RSDP_ID, RSDP_IDLEN) == 0) {
            p = &p[i];
            break;
        }
    }

    memcpy(res, p, sizeof(*res));
    munmap(p, RSDP_WIN_LEN);
    return 0;
}

int
main(void)
{
    char oemid[OEMID_SIZE + 1];
    struct acpi_rsdp rsdp;
    int error;

    error = get_acpi_rsdp(&rsdp);
    if (error < 0) {
        printf("error: failed to get window\n");
        return error;
    }

    /* Get the OEMID */
    memcpy(oemid, rsdp.oemid, OEMID_SIZE);
    oemid[OEMID_SIZE] = '\0';

    printf("rsdp revision: %d\n", rsdp.revision);
    printf("oemid: %s\n", oemid);
    return 0;
}
