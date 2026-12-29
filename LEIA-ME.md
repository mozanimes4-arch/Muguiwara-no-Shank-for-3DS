# Muguiwara no Shank for 3DS

Adaptação não oficial da campanha do Shank (Klei Entertainment, 2010) para o New Nintendo 3DS, com a tela de cima a 400 colunas.
Adaptação: **Nameless99_Afro, Malolo**.

**Este pacote não traz nada do jogo**: nem imagens, nem sons, nem filmes, nem fases, nem um CIA pronto. Traz só código. Para jogar, você precisa da sua própria cópia do Shank para PC; os scripts leem essa cópia e montam a versão de 3DS no seu computador.

[English instructions](README.md)

## O que é preciso

- **Shank** da Steam, instalado no PC
- **New 3DS, New 3DS XL ou New 2DS XL** desbloqueado, com o FBI e 850 MB livres no cartão SD (o 3DS antigo não foi testado)
- Windows 10 ou 11, com 5 GB livres (mais 2 GB se ainda não tiver o devkitPro)

Versões exatas de cada ferramenta e kit de desenvolvimento, espaço e memória: **[REQUISITOS.md](REQUISITOS.md)**.

## Montar (Windows)

Abra o PowerShell na pasta do pacote.

**1. Preparar o computador** (só na primeira vez; pergunta antes de cada instalação):

```powershell
powershell -ExecutionPolicy Bypass -File .\1_preparar.ps1
```

Se abrir o instalador do devkitPro, marque **3DS Development**.

**2. Montar o jogo:**

```powershell
powershell -ExecutionPolicy Bypass -File .\2_montar.ps1
```

O script procura o Shank na Steam. Se não o achar, diga onde está:

```powershell
powershell -ExecutionPolicy Bypass -File .\2_montar.ps1 -Jogo "D:\Jogos\Shank"
```

Se parar a meio, corra outra vez: continua de onde ficou.

**3. Instalar:** copie a pasta `PARA_O_3DS\cias` para o cartão SD e instale `Shank.cia` com o FBI. Os comandos do jogo e a nota sobre o som estão em `PARA_O_3DS\LEIA-ME.txt`.

Prefere o Homebrew Launcher? Acrescente `-Pasta` ao passo 2 e copie também a pasta `PARA_O_3DS\3ds`.

## Linux e macOS (não testado)

Instale Python 3.9+, `pip install -r requisitos.txt`, Node.js, FFmpeg, Chrome ou Chromium, o [devkitPro](https://devkitpro.org/wiki/Getting_Started) com `3ds-dev 3ds-zlib 3ds-libjpeg-turbo`, o [makerom](https://github.com/3DSGuy/Project_CTR) e o [bannertool](https://github.com/carstene1ns/3ds-bannertool) (no PATH). Corra `python3 montar.py --jogo "/pasta/do/Shank"`.

## Se algo falhar

- A mensagem diz qual o passo; os detalhes estão em `trabalho/registros/<passo>.txt`.
- «A pasta não tem todos os arquivos do Shank»: indique a pasta que tem dentro `bin`, `data` e `data-pc`. Na Steam: botão direito no Shank, *Gerenciar > Ver arquivos locais*, e copie esse caminho.
- «A cópia do jogo está incompleta»: na Steam, use *Propriedades > Arquivos instalados > Verificar integridade*.
- Aviso de arquivos diferentes: a sua edição não é igual à dos testes. A montagem tenta na mesma.
- devkitPro noutra pasta: acrescente `-DevkitPro "D:\pasta"` aos dois scripts.

## Como funciona

```
a sua cópia da Steam --> extrair --> converter para a tela --> traduzir a lógica para C --> compilar --> Shank.cia
```

1. **Conferir.** O `montar.py` acha o jogo e compara-o com o `original.json`, que só tem nomes, tamanhos e somas de controlo.
2. **Extrair.** Os scripts de `codigo/mugiwara_no_shanks` leem os formatos originais (fases, camadas, animações, interface, sons e filmes) para a pasta local `trabalho/`. A sua cópia não é alterada.
3. **Converter.** `codigo/portateis/ferramentas` junta e reduz os cenários para uma tela de 400 x 240, corta-os em páginas carregadas à medida que a câmera anda e guarda as imagens como texturas comprimidas ETC1 / ETC1A4, que a placa do 3DS lê diretamente. O som passa a ADPCM e os filmes a imagens JPEG com 400 pontos de largura, 30 por segundo.
4. **Traduzir.** A lógica do jogo foi refeita primeiro em JavaScript, numa versão para navegador. O `js2c.js` passa-a para C, para o console correr código nativo.
5. **Compilar.** O C gerado, o motor comum (`codigo/portateis/motor`) e a parte própria do console (`codigo/portateis/3ds/motor`: vídeo, som, comandos e gravações) são compilados com o devkitARM, e fechada num `Shank.cia` instalável pelo makerom.

## O que foi testado

- Jogado num New 3DS real: 60 quadros por segundo na primeira fase, medidos pelo registro do próprio jogo.
- 111 pontos da campanha dão o mesmo resultado nas versões de PSP e 3DS.
- A montagem completa foi feita do zero, a partir de uma cópia original, num PC com Windows. Não foram testados: a busca automática na Steam noutros PCs, Linux e macOS.

## Antes de publicar ou partilhar

- **Nunca** inclua `trabalho/`, `PARA_O_3DS/`, `baixados/` nem o `Shank.cia`: têm material do jogo ou programas de terceiros. O `.gitignore` já os deixa de fora.
- Corra `python confere_pacote.py --jogo "pasta do Shank"`.

Shank é uma obra e marca da Klei Entertainment. Este projeto não é da Klei nem da Nintendo, nem tem o apoio delas.
