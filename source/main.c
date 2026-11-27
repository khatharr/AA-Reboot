#include <stdio.h>
#include <stdbool.h>
#include <switch.h>

#define PAYLOAD_MAX_SIZE 0x24000

static u8 g_reboot_payload[PAYLOAD_MAX_SIZE];

int main(int argc, char **argv)
{
    Result rc;
    Service bpc = {0};
    Handle handle;
    consoleInit(NULL);

    if (R_FAILED(rc = setsysInitialize())) {
        printf("Failed to initialize set:sys: 0x%x\n", rc);
        goto done;
    }
    SetSysProductModel model;
    rc = setsysGetProductModel(&model);
    setsysExit();
    if (R_FAILED(rc) || (model != SetSysProductModel_Nx && model != SetSysProductModel_Copper)) {
        printf("Reboot to payload requires an Erista system.\n");
        goto done;
    }
    if (R_FAILED(rc = spsmInitialize())) {
        printf("Failed to initialize spsm: 0x%x\n", rc);
        goto done;
    }
    FILE *f = fopen("sdmc:/hekate.bin", "rb");
    if (f == NULL)
        f = fopen("sdmc:/bootloader/update.bin", "rb");
    if (f == NULL) {
        printf("Failed to open Hekate payload.\n");
        goto cleanup;
    }
    fread(g_reboot_payload, 1, sizeof(g_reboot_payload), f);
    fclose(f);

    // Atmosphere reboot-payload IPC protocol (bpc:ams, command 65001).
    smExit();
    rc = svcConnectToNamedPort(&handle, "bpc:ams");
    if (R_FAILED(rc)) {
        printf("Failed to connect to bpc:ams: 0x%x\n", rc);
        goto cleanup;
    }
    serviceCreate(&bpc, handle);
    rc = serviceDispatch(&bpc, 65001,
        .buffer_attrs = { SfBufferAttr_In | SfBufferAttr_HipcMapAlias },
        .buffers = { { g_reboot_payload, sizeof(g_reboot_payload) } },
    );
    serviceClose(&bpc);
    if (R_SUCCEEDED(rc))
        rc = spsmShutdown(true);
    printf("Reboot request returned: 0x%x\n", rc);

cleanup:
    spsmExit();
done:
    while (appletMainLoop()) {
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
    return 0;
}
