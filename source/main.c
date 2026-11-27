#include <stdio.h>
#include <stdbool.h>
#include <errno.h>
#include <string.h>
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
    if (R_FAILED(rc)) {
        printf("Failed to query product model: 0x%x\n", rc);
        goto done;
    }
    if (model != SetSysProductModel_Nx && model != SetSysProductModel_Copper) {
        printf("Reboot to payload requires an Erista system.\n");
        goto done;
    }
    if (R_FAILED(rc = spsmInitialize())) {
        printf("Failed to initialize spsm: 0x%x\n", rc);
        goto done;
    }
    FILE *f = fopen("sdmc:/hekate.bin", "rb");
    if (f == NULL && errno == ENOENT)
        f = fopen("sdmc:/bootloader/update.bin", "rb");
    if (f == NULL) {
        printf("Failed to open Hekate payload: %s\n", strerror(errno));
        goto cleanup;
    }
    size_t size = fread(g_reboot_payload, 1, sizeof(g_reboot_payload), f);
    int extra = fgetc(f);
    bool invalid = ferror(f) || size == 0 || extra != EOF;
    if (fclose(f) != 0)
        invalid = true;
    if (invalid) {
        printf("Payload is empty, unreadable, or exceeds 0x%x bytes.\n", PAYLOAD_MAX_SIZE);
        goto cleanup;
    }

    // Atmosphere reboot-payload IPC protocol (bpc:ams, command 65001).
    smExit();
    rc = svcConnectToNamedPort(&handle, "bpc:ams");
    if (R_FAILED(rc)) {
        printf("Failed to connect to bpc:ams: 0x%x\n", rc);
        Result sm_rc = smInitialize();
        if (R_FAILED(sm_rc))
            printf("Failed to restore sm: 0x%x\n", sm_rc);
        goto cleanup;
    }
    serviceCreate(&bpc, handle);
    rc = serviceDispatch(&bpc, 65001,
        .buffer_attrs = { SfBufferAttr_In | SfBufferAttr_HipcMapAlias },
        .buffers = { { g_reboot_payload, sizeof(g_reboot_payload) } },
    );
    if (R_FAILED(rc)) {
        printf("Failed to set reboot payload: 0x%x\n", rc);
    } else {
        rc = spsmShutdown(true);
        if (R_FAILED(rc))
            printf("Failed to request reboot: 0x%x\n", rc);
        else
            printf("Reboot requested.\n");
    }
    serviceClose(&bpc);
    // Restore the service manager session released for bpc:ams.
    Result sm_rc = smInitialize();
    if (R_FAILED(sm_rc))
        printf("Failed to restore sm: 0x%x\n", sm_rc);

cleanup:
    spsmExit();
done:
    printf("Press [+] to exit.\n");
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus)
            break;
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
    return 0;
}
