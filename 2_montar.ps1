# Monta a versao de 3DS. Uso: 2_montar.ps1 [-Jogo "C:\pasta\do\Shank"] [-DevkitPro "D:\devkitPro"] [-Pasta]
# -Pasta: faz tambem a versao em pasta, para o Homebrew Launcher
param([string]$Jogo, [string]$DevkitPro, [int]$Processos, [switch]$Pasta, [switch]$DoZero)
$A = @('-X', 'utf8', "$PSScriptRoot\montar.py"); if ($Jogo) { $A += '--jogo', $Jogo.TrimEnd('\') }; if ($DevkitPro) { $A += '--devkitpro', $DevkitPro.TrimEnd('\') }; if ($Processos) { $A += '--processos', $Processos }; if ($Pasta) { $A += '--pasta' }; if ($DoZero) { $A += '--do-zero' }
python @A; exit $LASTEXITCODE
