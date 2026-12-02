"""
Locked In - Analise do historico de estudo (computador)

Le os dados guardados no canal ThingSpeak e desenha tres graficos por dia:
  1. Minutos de foco
  2. Numero de interrupcoes (saidas da secretaria a meio de uma sessao)
  3. Luminosidade media durante o foco

Uso:
    pip install requests matplotlib
    python historico.py --canal 1234567 [--chave-leitura XXXX] [--dias 14]

A chave de leitura so e necessaria se o canal for privado.
"""

from __future__ import annotations

import argparse
from collections import defaultdict
from datetime import datetime

import matplotlib.pyplot as plt
import requests

ESTADO_FOCO = 1
ESTADO_AUSENTE = 2
INTERVALO_ENVIO_S = 20  # igual a ENVIO_INTERVALO_MS no firmware


def obter_dados(canal: str, chave: str | None, dias: int) -> list[dict]:
    url = f"https://api.thingspeak.com/channels/{canal}/feeds.json"
    params = {"days": dias, "results": 8000}
    if chave:
        params["api_key"] = chave
    resposta = requests.get(url, params=params, timeout=15)
    resposta.raise_for_status()
    return resposta.json().get("feeds", [])


def resumir_por_dia(feeds: list[dict]):
    minutos = defaultdict(float)
    interrupcoes = defaultdict(int)
    luz = defaultdict(list)
    estado_anterior = None

    for f in feeds:
        try:
            momento = datetime.fromisoformat(f["created_at"].replace("Z", "+00:00"))
            estado = int(float(f.get("field6") or 0))
            luz_pct = float(f.get("field2") or 0)
        except (ValueError, KeyError):
            continue

        dia = momento.astimezone().date()
        if estado == ESTADO_FOCO:
            minutos[dia] += INTERVALO_ENVIO_S / 60
            luz[dia].append(luz_pct)
        if estado == ESTADO_AUSENTE and estado_anterior != ESTADO_AUSENTE:
            interrupcoes[dia] += 1
        estado_anterior = estado

    dias = sorted(set(minutos) | set(interrupcoes))
    luz_media = {d: (sum(v) / len(v) if v else 0) for d, v in luz.items()}
    return dias, minutos, interrupcoes, luz_media


def desenhar(dias, minutos, interrupcoes, luz_media):
    if not dias:
        print("Sem dados no periodo escolhido.")
        return

    rotulos = [d.strftime("%d/%m") for d in dias]
    fig, eixos = plt.subplots(3, 1, figsize=(10, 9), sharex=True)
    fig.suptitle("Locked In - historico de estudo")

    eixos[0].bar(rotulos, [minutos[d] for d in dias], color="#2a9d8f")
    eixos[0].set_ylabel("Minutos de foco")

    eixos[1].bar(rotulos, [interrupcoes[d] for d in dias], color="#e76f51")
    eixos[1].set_ylabel("Interrupcoes")

    eixos[2].plot(rotulos, [luz_media.get(d, 0) for d in dias], marker="o", color="#e9c46a")
    eixos[2].set_ylabel("Luz media (%)")
    eixos[2].set_ylim(0, 100)

    for eixo in eixos:
        eixo.grid(axis="y", alpha=0.3)
    plt.tight_layout()
    plt.show()


def main():
    parser = argparse.ArgumentParser(description="Historico de estudo do Locked In")
    parser.add_argument("--canal", required=True, help="ID do canal ThingSpeak")
    parser.add_argument("--chave-leitura", default=None, help="Read API Key (canal privado)")
    parser.add_argument("--dias", type=int, default=14, help="Quantos dias para tras")
    args = parser.parse_args()

    feeds = obter_dados(args.canal, args.chave_leitura, args.dias)
    print(f"{len(feeds)} registos recebidos.")
    desenhar(*resumir_por_dia(feeds))


if __name__ == "__main__":
    main()
