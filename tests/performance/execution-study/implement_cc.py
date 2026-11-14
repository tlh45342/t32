from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-cc\src\t32-cc.c')
s=p.read_text()
a='''static void emit_load_local(
    FILE *output,
    uint32_t local_index,
    unsigned reg)
{
    if (local_index == 0u) {'''
b='''static void emit_load_local(
    FILE *output,
    uint32_t local_index,
    unsigned reg)
{
    uint32_t off = current_program && local_index < current_program->local_count
        ? current_program->locals[local_index].offset : local_index * 4u;
    if (off <= 2047u) {
        fprintf(output, "    ldwo r%u, r15, %u\\n", reg, off);
        return;
    }
    if (local_index == 0u) {'''
assert s.count(a)==1
s=s.replace(a,b)
a='''static void emit_store_local(
    FILE *output,
    uint32_t local_index,
    unsigned reg)
{
    if (local_index == 0u) {'''
b='''static void emit_store_local(
    FILE *output,
    uint32_t local_index,
    unsigned reg)
{
    uint32_t off = current_program && local_index < current_program->local_count
        ? current_program->locals[local_index].offset : local_index * 4u;
    if (off <= 2047u) {
        fprintf(output, "    stwo r%u, r15, %u\\n", reg, off);
        return;
    }
    if (local_index == 0u) {'''
assert s.count(a)==1
s=s.replace(a,b)
p.write_text(s)
print("Compiler: short-offset local load/store selection installed")
