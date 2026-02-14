#include <stdio.h>
#include <stdlib.h>
#include <ftdi.h>

static void eeprom_set(struct ftdi_context *ftdi,
                       enum ftdi_eeprom_value name,
                       int value)
{
    if (ftdi_set_eeprom_value(ftdi, name, value) < 0) {
        fprintf(stderr, "EEPROM set error: %s\n",
                ftdi_get_error_string(ftdi));
        exit(1);
    }
}

int main(void)
{
    struct ftdi_context *ftdi;
    int ret, eeprom_size;

    printf("FT232H EEPROM flasher\n");

    ftdi = ftdi_new();
    if (!ftdi) {
        fprintf(stderr, "Failed to create FTDI context\n");
        return 1;
    }

    /* Open FT232H */
    ret = ftdi_usb_open(ftdi, 0x0403, 0x6014);
    if (ret < 0) {
        fprintf(stderr, "Unable to open device: %s\n",
                ftdi_get_error_string(ftdi));
        return 1;
    }

    /* Initialize defaults */
    ftdi_eeprom_initdefaults(ftdi,
                             "RAINBAIN",
                             "upGX Dev Board",
                             "FT000001");

    /* Read current EEPROM */
    ret = ftdi_read_eeprom(ftdi);
    if (ret < 0) {
        fprintf(stderr, "EEPROM read failed: %s\n",
                ftdi_get_error_string(ftdi));
        return 1;
    }

    ftdi_get_eeprom_value(ftdi, CHIP_SIZE, &eeprom_size);
    printf("EEPROM size: %d bytes\n", eeprom_size);

    /* === Apply your FT_Prog settings === */

    /* USB IDs */
    eeprom_set(ftdi, VENDOR_ID, 0x0403);
    eeprom_set(ftdi, PRODUCT_ID, 0x6014);

    /* Power config */
    eeprom_set(ftdi, SELF_POWERED, 0);
    eeprom_set(ftdi, REMOTE_WAKEUP, 0);
    eeprom_set(ftdi, MAX_POWER, 100);

    /* Serial enabled */
    eeprom_set(ftdi, USE_SERIAL, 1);

    /* USB version unchanged */
    eeprom_set(ftdi, USE_USB_VERSION, 0);

    /* No inversion */
    eeprom_set(ftdi, INVERT, 0);

    /* CBUS = Tristate */
    eeprom_set(ftdi, CBUS_FUNCTION_0, 0);
    eeprom_set(ftdi, CBUS_FUNCTION_1, 0);
    eeprom_set(ftdi, CBUS_FUNCTION_2, 0);
    eeprom_set(ftdi, CBUS_FUNCTION_3, 0);
    eeprom_set(ftdi, CBUS_FUNCTION_4, 0);

    eeprom_set(ftdi, CHANNEL_C_DRIVER, 0);
    eeprom_set(ftdi, CHANNEL_D_DRIVER, 0);

    /* Build EEPROM image */
    ret = ftdi_eeprom_build(ftdi);
    if (ret < 0) {
        fprintf(stderr, "EEPROM build failed: %d\n", ret);
        return 1;
    }

    /* Flash EEPROM */
    ret = ftdi_write_eeprom(ftdi);
    if (ret < 0) {
        fprintf(stderr, "EEPROM write failed: %s\n",
                ftdi_get_error_string(ftdi));
        return 1;
    }

    printf("EEPROM successfully programmed.\n");

    ftdi_usb_close(ftdi);
    ftdi_free(ftdi);

    return 0;
}
