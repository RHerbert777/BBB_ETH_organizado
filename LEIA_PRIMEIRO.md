# BBB Ethernet: projeto organizado

Esta pasta e independente do projeto antigo. Os fontes foram copiados sem refatoracao.
O app recompilado aqui foi comparado byte a byte com uma recompilacao do projeto de origem feita na mesma execucao e com a mesma toolchain.
Isso verifica a organizacao; nao substitui testes de rede na BBB.

## Compilar

```sh
make
```

Use arm-none-eabi-gcc com seus headers, binutils e libgcc instalados. Para outro caminho da mesma toolchain: `make CROSS_COMPILE=/caminho/arm-none-eabi-`.
Os resultados ficam em `app`, `rts.elf` e `rts.map`; objetos em `build/`.

## Enviar para a BBB

Copie `app` para a pasta do servidor TFTP. No U-Boot:

```text
tftpboot 0x80000000 app
go 0x80000000
```

Teste no PC: `ping -c 4 192.168.1.2`. O teste UDP, se presente, fica em `tools/testar_udp.py`. A rede e o comportamento do programa sao os da origem.

## Onde estudar

- Raiz: aplicacao, startup, linker e rotinas locais de rede/PHY/MDIO.
- include/: configuracao do lwIP.
- drivers/ e drivers_C/: somente arquivos de hardware exigidos pelo compilador.
- lwip/: somente fontes e headers acessados nesta configuracao.
- soc/: headers do SoC antes localizados em mmc_lib/include; nenhum driver MMC foi acrescentado.
- docs/MAPA_ARQUIVOS.md: de onde veio cada arquivo e por que foi mantido.
- docs/UNIDADES_DE_COMPILACAO.txt: quais .c geram objetos e quais sao incluidos por outros.
- docs/manifesto.json: hashes e comparacao dos binarios.
- docs/SIMBOLOS.txt: simbolos que restaram no ELF; funcoes inline podem nao aparecer separadamente.

## Alteracoes de organizacao

O conteudo de minimo/ passou para a raiz. Os namespaces de headers do lwIP foram mantidos para evitar colisoes de nomes. O Makefile passou de ROOT := .. para ROOT := ., trocou o include de mmc_lib/include por soc e fixou o prefixo padrao da toolchain. Nenhuma funcao foi traduzida, removida ou corrigida.

Alguns headers de TCP/DHCP/RTC/interrupcao ainda podem ser necessarios para preprocessar outros arquivos, mesmo com esses servicos desabilitados. Os nomes nao indicam codigo ativo.
Os fontes ainda contem funcoes eliminadas no link. Este e um recorte de arquivos, nao uma reducao automatica do corpo das funcoes.

O programa ja e ARM de 32 bits. Converter C para Assembly ou passar a Thumb e uma etapa posterior. O runtime -lgcc e os headers de sistema continuam externos.
