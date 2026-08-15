/* T32 SORT application -- exercises arrays, loops, comparisons, and swaps. */
extern int puts(char *s);
extern int hex_to_string(int value, char *buffer);

int main(void)
{
    int values[8];
    int i;
    int j;
    int temp;
    char hex[9];

    values[0] = 0x31;
    values[1] = 0x07;
    values[2] = 0x2A;
    values[3] = 0x01;
    values[4] = 0x63;
    values[5] = 0x10;
    values[6] = 0x55;
    values[7] = 0x19;

    puts("SORT.BIN before:");
    for (i = 0; i < 8; i = i + 1) {
        hex_to_string(values[i], hex);
        puts(hex);
    }

    for (i = 0; i < 7; i = i + 1) {
        for (j = 0; j < 7 - i; j = j + 1) {
            if (values[j] > values[j + 1]) {
                temp = values[j];
                values[j] = values[j + 1];
                values[j + 1] = temp;
            }
        }
    }

    puts("SORT.BIN after:");
    for (i = 0; i < 8; i = i + 1) {
        hex_to_string(values[i], hex);
        puts(hex);
    }

    if (values[0] != 0x01) return 1;
    if (values[1] != 0x07) return 2;
    if (values[2] != 0x10) return 3;
    if (values[3] != 0x19) return 4;
    if (values[4] != 0x2A) return 5;
    if (values[5] != 0x31) return 6;
    if (values[6] != 0x55) return 7;
    if (values[7] != 0x63) return 8;

    puts("SORT.BIN PASS");
    return 0;
}
