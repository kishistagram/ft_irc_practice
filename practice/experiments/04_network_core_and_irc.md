# Study Notes — Network Core and IRC Protocol

実施日: 2026-12-03

実験01〜03から整理した設計上の理解。以下は通信経路の概念モデルであり、通常メッセージ転送の全経路をstraceで実測した結果ではない。

## AからBへの通信経路

```text
Client A process (user space)
    | send / write
    v
========== Kernel space ==========
Client A-side socket: Send Q
    | TCP connection 1
Server A-side socket: Recv Q (fd=4)
==================================
    | recv(4)
    v
========== Server user space =====
receiveData()
    | Client A._recvBuffer
processMessages()
    | Extract line / Add client ID
broadcast()
    | Client B._sendBuffer
sendData()
==================================
    | send(5)
    v
========== Kernel space ==========
Server B-side socket: Send Q (fd=5)
    | TCP connection 2
Client B-side socket: Recv Q
==================================
    | recv / read
    v
Client B process (user space)
```

同一OSで実行する場合、図中の2つのKernel spaceは同じカーネルを指す。TCPコネクションは2本あり、AとBが直接TCP通信するわけではない。

## 用語の区別

| 用語 | 存在場所・役割 |
|---|---|
| Clientプロセス | ncなど、独立したユーザ空間を持つプログラム |
| Clientオブジェクト | サーバのユーザ空間で接続先の状態を管理するC++オブジェクト |
| RecvBuffer / SendBuffer | サーバのユーザ空間にあるアプリケーションバッファ |
| TCP Socket | カーネルが管理する通信端点 |
| Recv Q / Send Q | カーネルが管理するソケットの送受信キュー |
| fd | プロセスからソケットを参照するための番号 |

## IRC追加前後の違い

```text
Before IRC                 After IRC
RecvBuffer                 RecvBuffer
    |                          |
Extract line              Extract IRC line (CRLF)
    |                          |
Add client ID             Parse command
    |                          |
broadcast()               Execute command
    |                          |
    |                     Build response / route
    v                          v
SendBuffer                 SendBuffer
```

例えば `PRIVMSG bob :Hello\r\n` は、サーバで解析され、宛先の検索と応答生成を経て、Bob用のSendBufferに追加される。

IRCを追加してもTCP接続やカーネルキューの基本構造は変わらない。主に変更するのはサーバのユーザ空間のメッセージ処理である。

| Network Core | IRC Protocol / Application Logic |
|---|---|
| socket / bind / listen / accept | PASS / NICK / USER |
| poll / recv / send | JOIN / PRIVMSG |
| 送受信バッファ管理 | チャンネル・権限管理 |
| TCP接続・切断管理 | 応答生成・宛先決定 |

`processMessages()` が接点になる。`broadcast()` は宛先に応じた処理に再設計し、切断処理にはチャンネル状態の更新などを追加する必要がある。

## 観測ツールの使い分け

| ツール | 観測対象 |
|---|---|
| tcpdump | TCP/IPパケット、ハンドシェイク |
| ss | ソケット状態、キューの滞留量 |
| strace | システムコールと戻り値 |
| /proc/PID/fd | プロセスのfd一覧 |

## 検証状況

- [x] TCP 3-way handshake
- [x] TCP接続両端のソケット・キュー表示
- [x] PIDとfdの対応
- [x] POLLIN後のaccept
- [x] 新規fdの監視対象への追加
- [x] 接続通知に伴うPOLLOUT追加・送信・監視解除
- [ ] 通常のA→Bメッセージ転送のstrace観測
- [ ] 部分受信・部分送信
- [ ] 低速クライアント・キュー滞留
- [ ] 異常切断・複数イベント同時発生

## 実装上の注意（コード確認による指摘、未検証）

添付の練習コードでは `fcntl(F_GETFL)` と `INADDR_LOOPBACK` が使用されている。提出用ft_ircでは評価条件に合わせて `fcntl(fd, F_SETFL, O_NONBLOCK)` と全インターフェースでの待受を確認する必要がある。
