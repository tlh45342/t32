#include "t32.h"
#include "t32_cli.h"
#include "t32_log.h"
#include <default_bios.h>
#include "machine_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#else
#include <unistd.h>
#endif

#define T32_DEFAULT_BIOS_ADDRESS UINT32_C(0x00001000)

int main(int argc, char **argv)
{
    t32_machine_t *machine;
    t32_cli_t cli;
    bool interactive;
    int result;
    bool run_on_start = false;
    uint8_t network_mac[6] = {0x02,0x53,0x59,0x00,0x02,0x01};
    const char *machine_path = NULL;

    machine = t32_create(T32_DEFAULT_MEMORY_SIZE);
    if (!machine) {
        fprintf(stderr, "t32-run: could not create machine\n");
        return 1;
    }

    if (argc >= 2 && argv[1][0] == '-') {
        int index = 1;
        while (index < argc) {
            unsigned device;
            if (strcmp(argv[index], "--run") == 0) {
                run_on_start = true;
                ++index;
                continue;
            }
            if (strcmp(argv[index], "--machine") == 0) {
                if (index + 1 >= argc) {
                    fprintf(stderr, "usage: t32-run [--machine definition.ini] [--run] [--disk0 image] [--disk1 image] [--net host]\n");
                    t32_destroy(machine);
                    return 1;
                }
                machine_path = argv[index + 1];
                index += 2;
                continue;
            }
            if (strcmp(argv[index], "--mac") == 0) {
                unsigned m[6];
                if (index+1>=argc || sscanf(argv[index+1], "%2x:%2x:%2x:%2x:%2x:%2x", &m[0],&m[1],&m[2],&m[3],&m[4],&m[5])!=6) {
                    fprintf(stderr, "t32-run: invalid --mac\n"); return 1;
                }
                for (unsigned k=0;k<6;++k) network_mac[k]=(uint8_t)m[k];
                index+=2;continue;
            }
            if (strcmp(argv[index], "--net") == 0) {
                if (index + 1 >= argc) {
                    fprintf(stderr, "usage: t32-run [--machine definition.ini] [--run] [--disk0 image] [--disk1 image] [--net host]\n");
                    t32_destroy(machine);
                    return 1;
                }
                char endpoint_name[64];
                snprintf(endpoint_name,sizeof(endpoint_name),"t32-run-%02x%02x%02x%02x%02x%02x",network_mac[0],network_mac[1],network_mac[2],network_mac[3],network_mac[4],network_mac[5]);
                if (!t32_net_attach(machine, argv[index + 1], 9999, endpoint_name, network_mac)) {
                    fprintf(stderr, "t32-run: could not attach NIC to Switchyard %s:9999\n", argv[index + 1]);
                    t32_destroy(machine);
                    return 1;
                }
                index += 2;
                continue;
            }
            if (index + 1 >= argc) {
                fprintf(stderr, "usage: t32-run [--machine definition.ini] [--run] [--disk0 image] [--disk1 image] [--net host]\n");
                t32_destroy(machine);
                return 1;
            }
            if (strcmp(argv[index], "--disk0") == 0) device = 0;
            else if (strcmp(argv[index], "--disk1") == 0) device = 1;
            else {
                fprintf(stderr, "t32-run: unknown option %s\n", argv[index]);
                t32_destroy(machine);
                return 1;
            }
            if (!t32_disk_attach_at(machine, device, argv[index + 1])) {
                fprintf(stderr, "t32-run: could not attach disk%u %s\n", device, argv[index + 1]);
                t32_destroy(machine);
                return 1;
            }
            index += 2;
        }

        if (machine_path) {
            vm_machine_config_t cfg;
            char error[256];
            const char *disks[4];
            unsigned device;

            if (!vm_machine_config_load(machine_path, &cfg, error, sizeof(error))) {
                fprintf(stderr, "t32-run: %s\n", error);
                t32_destroy(machine);
                return 1;
            }
            if (strcmp(cfg.architecture, "t32") != 0) {
                fprintf(stderr, "t32-run: machine definition is not architecture=t32\n");
                t32_destroy(machine);
                return 1;
            }
            disks[0] = cfg.ide0_master; disks[1] = cfg.ide0_slave;
            disks[2] = cfg.ide1_master; disks[3] = cfg.ide1_slave;
            for (device = 0; device < 4; ++device) {
                if (disks[device][0] && !t32_disk_attach_at(machine, device, disks[device])) {
                    fprintf(stderr, "t32-run: could not attach disk%u %s\n", device, disks[device]);
                    t32_destroy(machine);
                    return 1;
                }
            }
        }
    } else if (argc == 3) {
        uint32_t address = (uint32_t)strtoul(argv[2], NULL, 0);

        if (!t32_load_file(machine, argv[1], address)) {
            fprintf(stderr, "t32-run: could not load %s\n", argv[1]);
            t32_destroy(machine);
            return 1;
        }

        t32_set_pc(machine, address);
        t32_run(machine, 0);

        printf("state=%s\n", t32_state_name(t32_get_state(machine)));
        printf("pc=0x%08x\n", t32_get_pc(machine));
        printf("r0=0x%08x\n", t32_get_register(machine, 0));

        if (t32_get_halt_reason(machine)[0])
            printf("reason=%s\n", t32_get_halt_reason(machine));

        {
            int exit_code =
                t32_get_state(machine) == T32_STATE_ERROR ? 1 : 0;
            t32_destroy(machine);
            return exit_code;
        }
    }

    if (argc != 1 && !(argc >= 2 && argv[1][0] == '-')) {
        fprintf(stderr, "usage: t32-run [binary load-address] | [--machine definition.ini] [--run] [--disk0 image] [--disk1 image] [--net host]\n");
        t32_destroy(machine);
        return 1;
    }

    if (!t32_write_memory(machine,
                          T32_DEFAULT_BIOS_ADDRESS,
                          t32_default_bios,
                          t32_default_bios_size)) {
        fprintf(stderr, "t32-run: could not load embedded BIOS\n");
        t32_destroy(machine);
        return 1;
    }
    t32_set_pc(machine, T32_DEFAULT_BIOS_ADDRESS);

    if (run_on_start)
        t32_run(machine, 0);

    interactive = isatty(fileno(stdin)) != 0;
    t32_cli_init(&cli, machine, stdin, interactive);
    result = t32_cli_run(&cli);

    t32_log_close();
    t32_destroy(machine);
    return result;
}
