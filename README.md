# MANET Video Streaming Simulation: AODV vs OLSR

Simulacao ns-3 comparando os protocolos de roteamento **AODV** (reativo) e **OLSR** (proativo) para live streaming de video em redes MANET, utilizando o modelo de mobilidade **Gauss-Markov** como fator inedito.

Trabalho da disciplina **Avaliacao de Desempenho de Redes (ADR)** - UFABC.

## Resultados Principais

| Protocolo | Mobilidade | PDR (%) | Perda (%) | Delay (ms) | Jitter (ms) | Throughput (kbps) |
|-----------|------------|---------|-----------|------------|-------------|-------------------|
| AODV | Gauss-Markov | 74.64 | 25.36 | 28.91 | 1.84 | 3834.21 |
| OLSR | Gauss-Markov | 80.34 | 19.66 | 35.28 | 2.72 | 4127.03 |
| AODV | Random Waypoint | 82.91 | 17.09 | 23.38 | 1.69 | 4258.33 |
| OLSR | Random Waypoint | 87.68 | 12.32 | 16.80 | 1.33 | 4503.44 |

![Comparacao AODV vs OLSR](simulation-plots/combined-summary.png)

## Estrutura do Repositorio

```
scratch/
  manet-video-streaming.cc   # Script principal da simulacao ns-3
  run-all.sh                 # Script bash para rodar todas as combinacoes
  plot-results.py            # Script Python para gerar graficos
results/
  manet-video-streaming-summary.csv   # Resultados agregados
  manet-vs-*.csv                      # Throughput por segundo de cada cenario
  *.flowmon                           # XML detalhado do FlowMonitor
simulation-plots/
  *.png                               # Graficos comparativos
RESULTADOS-SIMULACAO.md               # Documentacao completa dos resultados
```

## Pre-requisitos

- [ns-3.45](https://www.nsnam.org/) compilado
- Python 3.11
- matplotlib + numpy (para graficos)

## Como Executar

```bash
# Copie o script para a pasta scratch/ do ns-3
cp scratch/manet-video-streaming.cc /caminho/para/ns-3-dev/scratch/

# Compile
cd /caminho/para/ns-3-dev
python3.11 ns3 build

# Rode todas as simulacoes
bash scratch/run-all.sh

# Gere os graficos
python3 scratch/plot-results.py
```

## Parametros da Simulacao

| Parametro | Valor |
|-----------|-------|
| Nos | 30 |
| Pares source/sink | 5 |
| Area | 500m x 500m |
| Velocidade media | 5 m/s |
| WiFi | 802.11g Ad-Hoc (54 Mbps) |
| Trafego | UDP CBR 1 Mbps/fluxo (pacotes 1024B) |
| Duracao | 300s (100s warmup + 200s medicao) |
| Gauss-Markov Alpha | 0.75 |

## Documentacao Detalhada

Veja [RESULTADOS-SIMULACAO.md](RESULTADOS-SIMULACAO.md) para analise completa dos resultados, explicacao dos parametros e conclusoes.
