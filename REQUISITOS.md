# Requisitos

[English](REQUIREMENTS.md) · [Voltar ao LEIA-ME](LEIA-ME.md)

O `1_preparar.ps1` confere tudo o que está nesta lista e propõe instalar o que faltar. Esta página é para quem quer saber exatamente o que é, ou prefere instalar à mão.

## 1. O jogo

Uma cópia do **Shank** para PC, da Steam (cerca de 2 GB instalado). O `original.json` lista os 1.272 arquivos de que a montagem precisa, com tamanhos e somas de controlo, e o `montar.py` confere-os primeiro.

## 2. Computador

|  | Necessário | Testado em |
|---|---|---|
| Sistema | Windows 10 ou 11, 64 bits | Windows 11 Pro 22H2 (10.0.22621) |
| Processador | x86 de 64 bits | AMD Ryzen 3 3200G, 4 núcleos |
| Memória | 8 GB sugeridos | 14 GB utilizáveis |
| Espaço livre | 5 GB, mais as ferramentas: cerca de 2 GB para o devkitPro | SSD |
| Internet | Só para baixar as ferramentas | — |
| Permissões | O instalador do devkitPro pode pedir direitos de administrador | — |

Medido no PC de teste, montando do zero com 4 passos ao mesmo tempo:

- Tempo: **19 minutos**
- Maior tamanho da pasta de montagem: **1,5 GB**
- Pico de memória da montagem: **2,5 GB (medido na montagem da PSP, que corre os mesmos passos de extração)**

Os 8 GB são uma sugestão com base nessa medição; não foi testado num PC com 8 GB. Para gastar menos memória, reduza os passos simultâneos: `.\2_montar.ps1 -Processos 2`.

## 3. Ferramentas gerais

| Ferramenta | Mínimo | Versão testada | Instalada por |
|---|---|---|---|
| [Python](https://www.python.org/) | 3.9 | 3.12.10 | winget `Python.Python.3.12` |
| [numpy](https://numpy.org/) | 1.26 | 2.5.5 | pip |
| [Pillow](https://python-pillow.org/) | 10.1 | 13.0.0 | pip |
| [Node.js](https://nodejs.org/) | — | 26.13.0 (LTS) | winget `OpenJS.NodeJS.LTS` |
| [FFmpeg (ffmpeg + ffprobe)](https://ffmpeg.org/) | — | 9.1 | winget `Gyan.FFmpeg` |
| [Microsoft Edge / Google Chrome](https://www.microsoft.com/edge) | — | Edge 159.0.4402.78 | Windows |
| [Windows PowerShell](https://learn.microsoft.com/powershell/) | — | 5.1 | Windows |

"—" quer dizer que não foi determinado um mínimo; use uma versão atual. O navegador só é usado em segundo plano, no seu PC, para desenhar as letras e a interface.

## 4. Kit de desenvolvimento (New 3DS)

No instalador do devkitPro, marque **3DS Development**. O `1_preparar.ps1` junta depois as duas bibliotecas extra. O devkitPro instala sempre a versão atual; as de baixo são as que foram usadas nos testes.

| Componente | Versão testada |
|---|---|
| [devkitPro installer](https://github.com/devkitPro/installer/releases/tag/v3.0.3) | 3.0.3 |
| [devkitARM](https://devkitpro.org/wiki/Getting_Started) | r68-1 (GCC 16.1.0) |
| [devkitarm-binutils](https://devkitpro.org/) | 2.46.0-1 |
| [devkitarm-newlib](https://devkitpro.org/) | 4.6.0.20260123-5 |
| [libctru](https://github.com/devkitPro/libctru) | 2.7.1-1 |
| [citro3d](https://github.com/devkitPro/citro3d) | 1.7.1-2 |
| [picasso](https://github.com/devkitPro/picasso) | 2.7.2-3 |
| [tex3ds](https://github.com/devkitPro/tex3ds) | 2.3.0-4 |
| [3dstools (3dsxtool, smdhtool)](https://github.com/devkitPro/3dstools) | 1.3.1-3 |
| [general-tools (bin2s)](https://github.com/devkitPro/general-tools) | 1.4.4-1 |
| [3ds-zlib](https://zlib.net/) | 1.3.1-1 |
| [3ds-libjpeg-turbo](https://libjpeg-turbo.org/) | 3.1.3-1 |
| [makerom](https://github.com/3DSGuy/Project_CTR/releases/tag/makerom-v0.19.0) | 0.19.0 |
| [bannertool](https://github.com/carstene1ns/3ds-bannertool/releases/tag/1.2.3) | 1.2.3 |

Para instalar os pacotes à mão, no terminal MSYS2 do devkitPro:

```bash
pacman -Sy --needed 3ds-dev 3ds-zlib 3ds-libjpeg-turbo
```

### Downloads conferidos pelo script

Um arquivo só é usado se o SHA-256 for o esperado:

| Arquivo | SHA-256 |
|---|---|
| `devkitProUpdater-3.0.3.exe` | `038a99dc84f1ca0b52e9e0e074a94a3b0672e6d7bf0988563f0ab0812dcbb38d` |
| `makerom-v0.19.0-win_x86_64.zip` | `88df4455e60556374e202d507f54ee03fac7493ec9554ab853157524b6d69db0` |
| `bannertool-1.2.3-windows.zip` | `d0f277bd875e2ad411844378155d27afe124780fcccbd81d9a594e886e2dd3c4` |

## 5. Console

|  |  |
|---|---|
| Modelo | New 3DS, New 3DS XL ou New 2DS XL. O 3DS antigo não foi testado |
| Programas | Desbloqueado, com o instalador FBI |
| Espaço livre | 850 MB no cartão SD durante a instalação |
| Som | `sdmc:/3ds/dspfirm.cdc`, criado uma vez com o DSP1 |
| Testado em | New 3DS |

## 6. Conferir as suas versões

```powershell
python --version
```

```powershell
node --version
```

```powershell
ffmpeg -version
```

```powershell
C:\devkitPro\devkitARM\bin\arm-none-eabi-gcc.exe --version
```

## 7. O que não foi testado

- Outros PCs além do de cima, Windows 10, Linux e macOS
- Instalar todas as ferramentas do zero, num PC limpo, com o `1_preparar.ps1`
- Versões diferentes das listadas
