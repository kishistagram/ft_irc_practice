# Experiment 02 — TCP Socket and Kernel Queues

実施日: 2026-12-03

## 目的

1本のTCPコネクションの両端にソケットが存在し、それぞれが送受信キューを持つことを確認する。

## 実験方法

サーバをポート6667で起動し、クライアントAを接続した状態で実行する。

```bash
nc 127.0.0.1 6667
# 別のターミナル
ss -tnp | grep ':6667'
```

`-t`: TCP、`-n`: 数値表示、`-p`: プロセス情報表示。

## 実測結果

```text
ESTAB 0      0           127.0.0.1:6667       127.0.0.1:41452 users:(("mini_serv_cpp",pid=85612,fd=4))
ESTAB 0      0           127.0.0.1:41452      127.0.0.1:6667  users:(("nc",pid=85864,fd=3))
```

| 項目 | サーバ側 | クライアント側 |
|---|---|---|
| Process | mini_serv_cpp | nc |
| PID | 85612 | 85864 |
| fd | 4 | 3 |
| Local Port | 6667 | 41452 |
| Peer Port | 41452 | 6667 |
| State | ESTAB | ESTAB |
| Recv-Q | 0 | 0 |
| Send-Q | 0 | 0 |

## 出力の解析

`ESTAB` は接続確立済み（ESTABLISHED）。Local/Peerが逆転している2行は、同じ接続の両端を示す。

```text
User space
    nc (PID 85864)          mini_serv_cpp (PID 85612)
         fd=3                         fd=4
           |                            |
-----------|----------------------------|-----------
Kernel space
    Client-side socket           Server-side socket
    127.0.0.1:41452              127.0.0.1:6667
       Send Q -------- TCP -------> Recv Q
       Recv Q <------- TCP -------- Send Q
```

- Recv-Q: 受信済みでアプリケーションがまだ読み出していないデータ量。
- Send-Q: 相手TCPからまだ確認応答されていないデータ量（未送信分も含む）。
- 0は観測時点の滞留量であり、バッファ容量ではない。
- fdはプロセスごとの番号であり、OS全体で一意ではない。

## 一般化

クライアントN個が各1接続を持ち、サーバにListening Socketが1個ある場合（対象システム全体のソケットを数える）:

| 項目 | 個数 |
|---|---:|
| TCPコネクション | N |
| クライアント側ソケット | N |
| サーバ側接続済みソケット | N |
| Listening Socket | 1 |
| 合計 | 2N+1 |
| 接続済みソケットの送受信キュー（概念上） | 4N |

## 追加確認（未実施）

```bash
# Listening Socketも表示
ss -tanp | grep ':6667'
# fd一覧（PIDは実行時の値に置き換える）
ls -l /proc/85612/fd
ls -l /proc/85864/fd
```

クライアントを2つ接続した状態では、対象のLISTENが1行、ESTABが4行になると予想される。今回のss実測はクライアント1個の状態のみ。
