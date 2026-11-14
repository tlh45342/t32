extern int puts(char *s);
extern int putchar(int ch);
extern int net_mmio_read32(int address);
extern int net_mmio_write32(int address, int value);
extern int net_mmio_write8(int address, int value);


int hex_digit(int value)
{
    value = value - (value / 16) * 16;
    if (value < 10) return 48 + value;
    return 65 + value - 10;
}

int print_hex_byte(int value)
{
    value = value - (value / 256) * 256;
    putchar(hex_digit(value / 16));
    putchar(hex_digit(value));
    return 0;
}

int print_mac(int lo, int hi)
{
    print_hex_byte(lo); putchar(58);
    print_hex_byte(lo / 256); putchar(58);
    print_hex_byte(lo / 65536); putchar(58);
    print_hex_byte(lo / 16777216); putchar(58);
    print_hex_byte(hi); putchar(58);
    print_hex_byte(hi / 256); putchar(10);
    return 0;
}

int tx_byte(int offset, int value)
{
    return net_mmio_write8(0x90005000 + 0x100 + offset, value);
}

int send_probe(int mac_lo, int mac_hi)
{
    char payload[21];
    int i;

    payload[0]=72; payload[1]=69; payload[2]=76; payload[3]=76; payload[4]=79;
    payload[5]=32; payload[6]=70; payload[7]=82; payload[8]=79; payload[9]=77;
    payload[10]=32; payload[11]=84; payload[12]=51; payload[13]=50; payload[14]=32;
    payload[15]=78; payload[16]=69; payload[17]=84; payload[18]=80; payload[19]=82;
    payload[20]=79;

    /* Broadcast destination. */
    i = 0;
    while (i < 6) { tx_byte(i, 255); i = i + 1; }

    /* Source MAC supplied by the virtual NIC. */
    tx_byte(6, mac_lo);
    tx_byte(7, mac_lo / 256);
    tx_byte(8, mac_lo / 65536);
    tx_byte(9, mac_lo / 16777216);
    tx_byte(10, mac_hi);
    tx_byte(11, mac_hi / 256);

    /* Experimental EtherType 0x88B5, network byte order. */
    tx_byte(12, 0x88);
    tx_byte(13, 0xB5);

    i = 0;
    while (i < 21) {
        tx_byte(14 + i, payload[i]);
        i = i + 1;
    }
    /* Pad to the existing Phase-2 probe's 60-byte frame. */
    i = 35;
    while (i < 60) { tx_byte(i, 0); i = i + 1; }

    net_mmio_write32(0x90005000 + 0x0C, 60);
    net_mmio_write32(0x90005000 + 0x08, 1);
    return net_mmio_read32(0x90005000 + 0x1C);
}

int main(void)
{
    int id;
    int status;
    int mac_lo;
    int mac_hi;
    int error;

    puts("T32 network probe");
    id = net_mmio_read32(0x90005000 + 0x00);
    if (id != 0x54334E31) {
        puts("NIC: not present");
        puts("netprobe: FAIL");
        return 1;
    }
    puts("interface: eth0");
    puts("device: T3N1");

    status = net_mmio_read32(0x90005000 + 0x04);
    if ((status / 1 - (status / (1 * 2)) * 2) == 0) {
        puts("link: down (NIC not attached to Switchyard)");
        puts("netprobe: NO LINK");
        return 0;
    }
    if ((status / 2 - (status / (2 * 2)) * 2) == 0) {
        puts("link: down");
        puts("netprobe: NO LINK");
        return 0;
    }
    puts("link: up");

    mac_lo = net_mmio_read32(0x90005000 + 0x14);
    mac_hi = net_mmio_read32(0x90005000 + 0x18);
    puts("MAC:");
    print_mac(mac_lo, mac_hi);

    status = net_mmio_read32(0x90005000 + 0x04);
    if ((status / 8 - (status / (8 * 2)) * 2) == 0) {
        puts("TX: not ready");
        puts("netprobe: FAIL");
        return 1;
    }

    error = send_probe(mac_lo, mac_hi);
    if (error != 0) {
        puts("TX: failed");
        puts("netprobe: FAIL");
        return 1;
    }
    puts("TX: 60-byte test frame sent");
    puts("EtherType: 0x88B5");
    puts("netprobe: PASS");
    return 0;
}
