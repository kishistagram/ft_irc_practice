# Experiment 01 — TCP 3-way Handshake

実施日: 2026-12-03

## 目的

`connect()` を契機として、LinuxカーネルがTCP接続を確立する過程を観測する。

## 実験方法

1. Terminal 1: `mini_serv_cpp` をポート6667で起動する。
2. Terminal 2: パケットをキャプチャする。

   ```bash
   sudo tcpdump -i lo -nn 'tcp port 6667'
   ```

3. Terminal 3: クライアントAを接続する。

   ```bash
   nc 127.0.0.1 6667
   ```

`-i lo` はループバックインターフェース、`-nn` は名前解決を無効化する指定。フィルタは送信元または宛先のTCPポート6667を対象とする。

## 実測結果

```text
13:12:10.105747 IP 127.0.0.1.41452 > 127.0.0.1.6667: Flags [S], seq 307611192, win 65495, options [mss 65495,sackOK,TS val 3922756232 ecr 0,nop,wscale 10], length 0
13:12:10.105757 IP 127.0.0.1.6667 > 127.0.0.1.41452: Flags [S.], seq 166237422, ack 307611193, win 65483, options [mss 65495,sackOK,TS val 3072169054 ecr 3922756232,nop,wscale 10], length 0
13:12:10.105761 IP 127.0.0.1.41452 > 127.0.0.1.6667: Flags [.], ack 1, win 64, options [nop,nop,TS val 3922756232 ecr 3072169054], length 0
```

## 出力の解析

```text
Client A :41452                         Server :6667
       |                                     |
       | ------ SYN (seq=307611192) -------> |
       | <-- SYN+ACK (seq=166237422, ------- |
       |             ack=307611193)          |
       | ------ ACK (ack=166237423) -------> |
       |                                     |
                  ESTABLISHED
```

- `[S]`: SYN。クライアントから接続要求。
- `[S.]`: SYN+ACK。サーバからの応答。
- `[.]`: ACK。クライアントからの確認応答。
- SYNはペイロードがなくてもシーケンス番号を1消費する。
- 最後の `ack 1` は相対値。絶対値は `166237423`。
- `length 0` はアプリケーションデータがないことを示す。
- `41452` はクライアント側の一時ポート。

| 項目 | 意味 |
|---|---|
| seq | シーケンス番号 |
| ack | 次に期待するシーケンス番号 |
| win | TCP受信ウィンドウのヘッダ値 |
| mss | 最大セグメントサイズ |
| sackOK | Selective ACKの許可 |
| TS val / ecr | Timestamp / エコー値 |
| wscale | Window Scaleのシフト数 |
| length | TCPペイロード長 |

絶対シーケンス番号を表示する場合:

```bash
sudo tcpdump -i lo -nn -S 'tcp port 6667'
```

最初のSYNから最後のACKまでの観測時間は14μs。これは `connect()` や `accept()` の実行時間全体ではない。

## 結論

- サーバは `socket()` → `bind()` → `listen()` で接続受付を準備する。
- クライアントの `connect()` を契機にカーネルがハンドシェイクを処理する。
- 通常のTCP接続では、確立された接続がaccept queueに入り、サーバは `accept()` で取得する。
- tcpdumpだけでは `accept()` の呼び出し時刻は確認できない。
- ft_ircのMandatoryではサーバから接続を開始しないため、`connect()` は通常不要。
