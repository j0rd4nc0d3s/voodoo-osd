/* voodoo-osd - which 3dfx PCI devices (vendor 121Ah) the system has, read from
 * the registry (read only). Used when Glide does not say which card it is, or says it wrong. */
#include "vo_core.h"

#define MAX_KEYS 512

/* "VEN_121A&DEV_0005..." (with or without a "PCI\" prefix) -> VO_PCI_* bit. */
static unsigned device_bit(const char *id)
{
    static const char want[] = "VEN_121A&DEV_000";
    unsigned i, d;
    char c;

    if (id[0] == 'P' && id[1] == 'C' && id[2] == 'I' && id[3] == '\\')
        id += 4;
    for (i = 0; want[i] != '\0'; i++) {
        c = id[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (c != want[i])
            return 0;
    }
    c = id[i];
    if (c >= '0' && c <= '9')
        d = (unsigned)(c - '0');
    else if (c >= 'A' && c <= 'F')
        d = (unsigned)(c - 'A' + 10);
    else if (c >= 'a' && c <= 'f')
        d = (unsigned)(c - 'a' + 10);
    else
        return 0;
    if (d == 1)
        return VO_PCI_VOODOO;
    if (d == 2)
        return VO_PCI_VOODOO2;
    if (d == 3)
        return VO_PCI_BANSHEE;
    if (d == 4 || d == 5)
        return VO_PCI_VOODOO3;
    return d >= 6 ? VO_PCI_VSA100 : 0;
}

/* Windows 9x/ME: the devices present right now. */
static unsigned scan_present(void)
{
    HKEY root, sub;
    unsigned bits = 0;
    DWORD i;

    if (RegOpenKeyExA(HKEY_DYN_DATA, "Config Manager\\Enum", 0, KEY_READ, &root) !=
        ERROR_SUCCESS)
        return 0;
    for (i = 0; i < MAX_KEYS; i++) {
        char name[64], id[128];
        DWORD len = sizeof name, size = sizeof id - 1, type = 0;

        if (RegEnumKeyExA(root, i, name, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
            break;
        if (RegOpenKeyExA(root, name, 0, KEY_READ, &sub) != ERROR_SUCCESS)
            continue;
        if (RegQueryValueExA(sub, "HardWareKey", NULL, &type, (LPBYTE)id, &size) ==
                ERROR_SUCCESS && type == REG_SZ && size < sizeof id) {
            id[size] = '\0';
            bits |= device_bit(id);
        }
        RegCloseKey(sub);
    }
    RegCloseKey(root);
    return bits;
}

/* Windows 2000/XP (and the fallback): every device ever installed. */
static unsigned scan_installed(void)
{
    HKEY root;
    unsigned bits = 0;
    DWORD i;

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Enum\\PCI", 0,
                      KEY_READ, &root) != ERROR_SUCCESS &&
        RegOpenKeyExA(HKEY_LOCAL_MACHINE, "Enum\\PCI", 0, KEY_READ, &root) !=
        ERROR_SUCCESS)
        return 0;
    for (i = 0; i < MAX_KEYS; i++) {
        char name[128];
        DWORD len = sizeof name;

        if (RegEnumKeyExA(root, i, name, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
            break;
        bits |= device_bit(name);
    }
    RegCloseKey(root);
    return bits;
}

unsigned vo_pci_scan(void)
{
    unsigned bits = scan_present();

    return bits != 0 ? bits : scan_installed();
}
