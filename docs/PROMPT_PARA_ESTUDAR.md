# Prompt opcional para estudar com outra IA

Este projeto ja compila para ARM de 32 bits (-mcpu=cortex-a8 -marm). Nesta etapa quero somente entender o codigo, sem alterar arquivos.

1. Leia Makefile, docs/MAPA_ARQUIVOS.md e docs/UNIDADES_DE_COMPILACAO.txt.
2. Explique main(), network_init(), minimal_phy_init() e o polling RX/TX, citando os arquivos.
3. Distinga unidades compiladas de arquivos .c incluidos pelo net_stack.c; evite duplicar simbolos.
4. Nao remova headers pelo nome: TCP/DHCP/MMC podem aparecer em nomes sem integrar esses servicos.
5. Descreva dependencias externas, incluindo -lgcc. Nao presuma um programa 100% Assembly.
6. Antes de uma futura traducao, esclareca ARM/A32, Thumb/T32 e o que deve ser escrito manualmente.
7. Numa alteracao futura, trate um modulo por vez, recompile e teste na BBB. Mudancas no codigo exigem novos testes; nao use a igualdade do binario deste recorte para valida-las.
