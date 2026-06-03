"""
Gerador de arquivo de texto grande para o Trabalho Prático 1 (P3).

Gera um arquivo com palavras aleatórias separadas por espaços,
atingindo aproximadamente 50 MB conforme sugerido pelo enunciado.

Uso:
    python gerar_texto.py
    python gerar_texto.py --saida meu_arquivo.txt --tamanho 50
"""

import random
import string
import argparse
import sys

def gerar_palavra(min_len=3, max_len=12):
    """Gera uma palavra aleatória com letras minúsculas."""
    tamanho = random.randint(min_len, max_len)
    return ''.join(random.choices(string.ascii_lowercase, k=tamanho))

def gerar_arquivo(caminho, tamanho_mb):
    """Gera um arquivo de texto com palavras aleatórias."""
    tamanho_alvo = tamanho_mb * 1024 * 1024  # em bytes
    print(f"Gerando arquivo '{caminho}' com ~{tamanho_mb} MB...")

    escrito = 0
    palavras_geradas = 0

    with open(caminho, 'w', encoding='ascii') as f:
        while escrito < tamanho_alvo:
            # Gera um lote de palavras de uma vez (mais eficiente)
            lote = ' '.join(gerar_palavra() for _ in range(1000))
            lote += '\n'
            f.write(lote)
            escrito += len(lote)
            palavras_geradas += 1000

            # Progresso a cada 5 MB
            if escrito % (5 * 1024 * 1024) < len(lote):
                progresso = escrito / (1024 * 1024)
                print(f"  {progresso:.1f} MB / {tamanho_mb} MB escritos...", flush=True)

    tamanho_real = escrito / (1024 * 1024)
    print(f"\nArquivo gerado com sucesso!")
    print(f"  Tamanho real  : {tamanho_real:.2f} MB")
    print(f"  Palavras aprox: {palavras_geradas:,}")
    print(f"  Caminho       : {caminho}")

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Gera arquivo de texto para o trabalho P3')
    parser.add_argument('--saida',   default='texto_grande.txt', help='Caminho do arquivo de saída')
    parser.add_argument('--tamanho', type=int, default=50,       help='Tamanho alvo em MB (padrão: 50)')
    args = parser.parse_args()

    gerar_arquivo(args.saida, args.tamanho)
