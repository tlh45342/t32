from pathlib import Path
p=Path(r'O:\t32\toolchain\t32-cc\src\t32-cc.c')
s=p.read_text()
start=s.index('    } else if (node->operator_kind == TOK_EQ ||\n               node->operator_kind == TOK_NE) {',s.index('static int emit_expression_node('))
end=s.index('    } else {\n        return 0;\n    }',start)
replacement='''    } else if (node->operator_kind == TOK_EQ) {
        fprintf(output, "    seq  r%u, r%u, r%u\\n", destination, destination, next_register);
    } else if (node->operator_kind == TOK_NE) {
        fprintf(output, "    sne  r%u, r%u, r%u\\n", destination, destination, next_register);
    } else if (node->operator_kind == TOK_LT) {
        fprintf(output, "    slt  r%u, r%u, r%u\\n", destination, destination, next_register);
    } else if (node->operator_kind == TOK_GT) {
        fprintf(output, "    slt  r%u, r%u, r%u\\n", destination, next_register, destination);
    } else if (node->operator_kind == TOK_LE) {
        fprintf(output, "    sle  r%u, r%u, r%u\\n", destination, destination, next_register);
    } else if (node->operator_kind == TOK_GE) {
        fprintf(output, "    sle  r%u, r%u, r%u\\n", destination, next_register, destination);
'''
s=s[:start]+replacement+s[end:]
# Keep old helper functions for now (unused warnings only) until validation.
p.write_text(s)
print('comparison instruction selection installed')
