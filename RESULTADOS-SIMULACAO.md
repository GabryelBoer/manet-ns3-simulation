# Simulacao ns-3: AODV vs OLSR para Live Streaming em MANET com Gauss-Markov

## 1. Visao Geral

Esta simulacao compara dois protocolos de roteamento para redes MANET aplicados a cenarios de live streaming de video:

- **AODV** (Ad hoc On-Demand Distance Vector) - protocolo **reativo** que descobre rotas apenas quando necessario
- **OLSR** (Optimized Link State Routing) - protocolo **proativo** que mantem tabelas de roteamento atualizadas continuamente

A contribuicao inedita e o uso do **modelo de mobilidade Gauss-Markov**, que preserva correlacao temporal na velocidade dos nos (mais realista que o Random Waypoint tradicional).

---

## 2. Parametros da Simulacao

| Parametro | Valor |
|-----------|-------|
| Simulador | ns-3.45 |
| Nos | 30 |
| Pares source/sink | 5 |
| Area | 500m x 500m |
| Velocidade media | 5 m/s |
| WiFi | 802.11g (54 Mbps) Ad-Hoc |
| Modelo de propagacao | Friis |
| Potencia de transmissao | 20 dBm |
| Trafego | UDP CBR 1 Mbps por fluxo (pacotes de 1024 bytes) |
| Duracao total | 300s (100s warmup + 200s medicao) |
| Gauss-Markov Alpha | 0.75 |
| Gauss-Markov TimeStep | 1s |
| Coleta de metricas | FlowMonitor |

### Modelos de Mobilidade

- **Gauss-Markov (Alpha = 0.75)**: A velocidade, direcao e pitch de cada no em cada instante sao calculados com base no valor anterior, na media e em uma variavel gaussiana. O parametro Alpha controla a "memoria" do movimento: Alpha proximo de 1 = mais previsivel, proximo de 0 = mais aleatorio.
- **Random Waypoint**: Cada no escolhe um destino aleatorio na area, se desloca ate la com velocidade aleatoria, e repete. Nao ha correlacao entre movimentos consecutivos.

---

## 3. Arquivos do Projeto

| Arquivo | Descricao |
|---------|-----------|
| `scratch/manet-video-streaming.cc` | Script principal da simulacao ns-3 |
| `scratch/run-all.sh` | Script bash para rodar todas as 4 combinacoes |
| `scratch/plot-results.py` | Script Python para gerar graficos comparativos |
| `manet-video-streaming-summary.csv` | Resultados agregados de todas as simulacoes |
| `manet-vs-AODV-GaussMarkov.csv` | Throughput por segundo: AODV + Gauss-Markov |
| `manet-vs-OLSR-GaussMarkov.csv` | Throughput por segundo: OLSR + Gauss-Markov |
| `manet-vs-AODV-RandomWaypoint.csv` | Throughput por segundo: AODV + RandomWaypoint |
| `manet-vs-OLSR-RandomWaypoint.csv` | Throughput por segundo: OLSR + RandomWaypoint |
| `AODV_GaussMarkov.flowmon` | XML detalhado do FlowMonitor (AODV+GM) |
| `OLSR_GaussMarkov.flowmon` | XML detalhado do FlowMonitor (OLSR+GM) |
| `AODV_RandomWaypoint.flowmon` | XML detalhado do FlowMonitor (AODV+RWP) |
| `OLSR_RandomWaypoint.flowmon` | XML detalhado do FlowMonitor (OLSR+RWP) |
| `simulation-plots/` | Pasta com todos os graficos gerados |

---

## 4. Como Executar

### Pre-requisitos

- ns-3.45 compilado
- Python 3.11 (necessario para o ns3 build system)
- Python 3 com matplotlib e numpy (para graficos)

### Compilar

```bash
cd /Users/gabryelboer/ns-3-dev
python3.11 ns3 build
```

### Rodar todas as simulacoes

```bash
bash scratch/run-all.sh
```

### Rodar simulacoes individualmente

```bash
# AODV + Gauss-Markov
python3.11 ns3 run "scratch/manet-video-streaming --protocol=AODV --mobility=GaussMarkov"

# OLSR + Gauss-Markov
python3.11 ns3 run "scratch/manet-video-streaming --protocol=OLSR --mobility=GaussMarkov"

# AODV + Random Waypoint
python3.11 ns3 run "scratch/manet-video-streaming --protocol=AODV --mobility=RandomWaypoint"

# OLSR + Random Waypoint
python3.11 ns3 run "scratch/manet-video-streaming --protocol=OLSR --mobility=RandomWaypoint"
```

### Gerar graficos

```bash
source .venv/bin/activate
python scratch/plot-results.py
```

Os graficos serao salvos em `simulation-plots/`.

### Parametros CLI disponiveis

| Parametro | Default | Descricao |
|-----------|---------|-----------|
| `--protocol` | AODV | Protocolo de roteamento (AODV, OLSR) |
| `--mobility` | GaussMarkov | Modelo de mobilidade (GaussMarkov, RandomWaypoint) |
| `--nodes` | 30 | Numero de nos |
| `--sinks` | 5 | Numero de pares source/sink |
| `--time` | 300 | Duracao total da simulacao (s) |
| `--warmup` | 100 | Tempo de warmup antes do trafego iniciar (s) |
| `--speed` | 5.0 | Velocidade media dos nos (m/s) |
| `--area` | 500 | Lado da area quadrada (m) |
| `--alpha` | 0.75 | Parametro Alpha do Gauss-Markov |
| `--txp` | 20.0 | Potencia de transmissao (dBm) |
| `--csv` | manet-video-streaming.csv | Arquivo CSV por segundo |
| `--summary` | manet-video-streaming-summary.csv | Arquivo CSV resumo |
| `--traceMobility` | false | Gerar arquivo de trace de mobilidade |

---

## 5. Resultados

### 5.1 Tabela Comparativa

| Protocolo | Mobilidade | PDR (%) | Perda (%) | Delay (ms) | Jitter (ms) | Throughput (kbps) |
|-----------|------------|---------|-----------|------------|-------------|-------------------|
| AODV | Gauss-Markov | 74.64 | 25.36 | 28.91 | 1.84 | 3834.21 |
| OLSR | Gauss-Markov | 80.34 | 19.66 | 35.28 | 2.72 | 4127.03 |
| AODV | Random Waypoint | 82.91 | 17.09 | 23.38 | 1.69 | 4258.33 |
| OLSR | Random Waypoint | 87.68 | 12.32 | 16.80 | 1.33 | 4503.44 |

### 5.2 Graficos

Os graficos estao salvos na pasta `simulation-plots/`:

- `pdr.png` - Packet Delivery Ratio
- `packet-loss.png` - Taxa de Perda de Pacotes
- `delay.png` - Atraso Medio Fim-a-Fim
- `jitter.png` - Variacao do Atraso (Jitter)
- `throughput.png` - Throughput Total da Rede
- `combined-summary.png` - Painel combinado com as 4 metricas principais

---

## 6. Analise dos Resultados

### 6.1 OLSR supera AODV em PDR e Throughput

O OLSR apresentou **PDR superior** ao AODV em ambos os modelos de mobilidade:
- Gauss-Markov: OLSR 80.34% vs AODV 74.64% (+5.7 pontos percentuais)
- Random Waypoint: OLSR 87.68% vs AODV 82.91% (+4.77 pp)

Isso se justifica pela natureza **proativa** do OLSR: ele mantem tabelas de rotas atualizadas constantemente via mensagens HELLO e TC (Topology Control), permitindo que pacotes sejam encaminhados imediatamente sem aguardar descoberta de rota. O AODV, sendo reativo, precisa iniciar um processo de Route Discovery (RREQ/RREP) quando nao tem rota disponivel, causando perda de pacotes durante esse intervalo.

### 6.2 Impacto do Modelo de Mobilidade Gauss-Markov

O Gauss-Markov **degrada significativamente** o desempenho de ambos os protocolos comparado ao Random Waypoint:

| Metrica | AODV: GM vs RWP | OLSR: GM vs RWP |
|---------|-----------------|-----------------|
| PDR | 74.64% vs 82.91% (-8.27 pp) | 80.34% vs 87.68% (-7.34 pp) |
| Perda | 25.36% vs 17.09% (+8.27 pp) | 19.66% vs 12.32% (+7.34 pp) |
| Delay | 28.91 vs 23.38 ms (+23.6%) | 35.28 vs 16.80 ms (+110%) |
| Jitter | 1.84 vs 1.69 ms (+8.9%) | 2.72 vs 1.33 ms (+104.5%) |

A explicacao esta na **correlacao temporal** do Gauss-Markov: quando um no comeca a se afastar de seus vizinhos, ele tende a continuar se afastando (a velocidade e direcao nao mudam bruscamente), criando **desconexoes mais prolongadas**. No Random Waypoint, a mudanca de direcao e instantanea, permitindo que nos que se afastaram voltem a se reconectar mais rapidamente.

Essa caracteristica torna o Gauss-Markov **mais realista** para cenarios reais (pedestres, veiculos), onde o movimento tem inercia. E tambem e o que torna esta analise um **fator inedito** da pesquisa: a maioria dos estudos usa apenas Random Waypoint.

### 6.3 Trade-off Delay vs PDR no OLSR com Gauss-Markov

Sob Gauss-Markov, o OLSR apresenta **delay 22% maior** que o AODV (35.28 vs 28.91 ms), apesar de ter melhor PDR. Isso ocorre porque o OLSR encaminha pacotes por rotas que podem estar desatualizadas (a tabela de rotas e atualizada periodicamente, nao instantaneamente), gerando retransmissoes e enfileiramento. O AODV, ao descobrir rotas sob demanda, tende a usar rotas mais "frescas", com menor delay por pacote - porem descarta os pacotes que chegam durante a fase de descoberta.

Para aplicacoes de live streaming, esse trade-off e relevante: o OLSR entrega **mais pacotes** (melhor para qualidade geral do video), mas com **mais variacao** no tempo de entrega (pior para suavidade da reproducao).

### 6.4 Jitter e Qualidade de Streaming

O jitter sob Gauss-Markov e ate **2x maior** no OLSR (2.72 ms) comparado ao Random Waypoint (1.33 ms). Para live streaming, jitter alto causa:
- Buffers maiores no receptor
- Pauses e saltos na reproducao
- Degradacao perceptivel da QoE (Quality of Experience)

O AODV mantem jitter mais estavel entre os dois modelos (1.84 vs 1.69 ms), indicando que sua abordagem reativa produz caminhos mais consistentes quando encontrados.

---

## 7. Conclusoes

1. **OLSR e mais adequado para live streaming em MANET** quando a prioridade e maximizar a taxa de entrega de pacotes (PDR) e throughput, aceitando um aumento moderado no delay.

2. **AODV pode ser preferivel** em cenarios onde delay e jitter baixos sao criticos (ex.: videoconferencia interativa), pois oferece menor variacao no atraso.

3. **O modelo Gauss-Markov impoe desafios significativos** a ambos os protocolos, com degradacao de 7-8 pontos percentuais no PDR. Isso evidencia que simulacoes baseadas apenas em Random Waypoint podem **superestimar** o desempenho real dos protocolos.

4. A **correlacao temporal** do Gauss-Markov (Alpha = 0.75) e mais representativa de cenarios reais como operacoes de resgate, eventos urbanos e mobilidade veicular, tornando esses resultados mais confiaves para aplicacoes praticas.

---

## 8. Trabalhos Futuros

- Variar o parametro Alpha do Gauss-Markov (0.25, 0.50, 0.75, 1.0) para analisar o impacto da correlacao temporal
- Aumentar o numero de nos (50, 100) para avaliar escalabilidade
- Testar com trafego VBR (Variable Bit Rate) para simular codificacao de video mais realista
- Incluir metricas de QoE (PSNR, SSIM) usando traces de video reais
- Comparar com protocolos hibridos ou multipath (ex.: MMDSR, QSMVM)
