# Experiment 03 — poll / accept / send with strace

実施日: 2026-12-03

## 目的

新規接続の検出から接続通知の送信まで、システムコールの順序とPOLLOUTの動的な管理を確認する。

## 実験方法

1. サーバをポート6667で起動し、`nc 127.0.0.1 6667` でClient Aを接続する。
2. 別のターミナルでPIDを確認し、straceを実行する。

   ```bash
   ss -tnp | grep ':6667'
   sudo strace -p 85612 -e trace=poll,accept,recvfrom,sendto
   ```

3. さらに別のターミナルでClient Bを接続する。

   ```bash
   nc 127.0.0.1 6667
   ```

`-p` は対象PID、`-e trace=` は追跡対象のシステムコール。PIDは再実験時に置き換える。

## 実測結果（主要部分の抜粋）

```text
poll([{fd=3, events=POLLIN}, {fd=4, events=POLLIN}], 2, 1000) = 0 (Timeout)
poll([{fd=3, events=POLLIN}, {fd=4, events=POLLIN}], 2, 1000) = 1 ([{fd=3, revents=POLLIN}])
accept(3, {sa_family=AF_INET, sin_port=htons(50262), sin_addr=inet_addr("127.0.0.1")}, [16]) = 5
poll([{fd=3, events=POLLIN}, {fd=4, events=POLLIN|POLLOUT}, {fd=5, events=POLLIN}], 3, 1000) = 1 ([{fd=4, revents=POLLOUT}])
sendto(4, "server: client 1 just arrived\n", 30, 0, NULL, 0) = 30
poll([{fd=3, events=POLLIN}, {fd=4, events=POLLIN}, {fd=5, events=POLLIN}], 3, 1000) = 0 (Timeout)
```

## 出力の解析

| fd | 役割 |
|---|---|
| 3 | Listening Socket |
| 4 | Client Aとの通信用ソケット（peer port 41452） |
| 5 | Client Bとの通信用ソケット（peer port 50262） |

| 段階 | 観測結果 | 対応する処理 |
|---|---|---|
| 1 | poll = 0 | 1000msのタイムアウト |
| 2 | fd=3にPOLLIN | handleListenEvents() |
| 3 | accept(3, ...) = 5 | acceptClient() |
| 4 | fd=5追加、fd=4にPOLLOUT追加 | broadcast() / updatePollEvents() |
| 5 | fd=4にPOLLOUT | sendData() |
| 6 | sendto = 30 | カーネルが30バイトを受け付けたというログ |
| 7 | fd=4のPOLLOUT解除 | updatePollEvents() |

### コードとの対応

`acceptClient()` はClientオブジェクトを登録し、新しいfdをpollの監視対象に追加する。その後 `broadcast()` が既存クライアントの送信バッファへ通知を追加する。

```cpp
it->second.getSendBuffer().append(message);
```

この段階ではまだ `send()` していない。

次のループで `updatePollEvents()` がPOLLOUTを追加する。

```cpp
_pollFds[i].events = POLLIN;
// Clientが存在し、SendBufferが空でない場合
_pollFds[i].events |= POLLOUT;
```

`poll()` でPOLLOUTが検出されてから `sendData()` を実行し、成功した分だけバッファから削除する。

```cpp
ssize_t bytes = send(fd, buffer.c_str(), buffer.size(), 0);
// 成功時
buffer.erase(0, bytes);
```

今回のLinux環境では `send()` が `sendto` システムコールとして観測される。成功したバイト数は相手アプリケーションが読んだことを保証しない。

**ログの注意:** 表示された通知文字列は改行込みで30バイトではなく30より短い（`server: client 1 just arrived\n` は29バイト）。straceの引数・戻り値は30と記録されているため、元ログは変更せず、差の原因は未確認とする。

### シグナル

```text
ERESTART_RESTARTBLOCK (Interrupted by signal)
--- SIGWINCH {si_signo=SIGWINCH, si_code=SI_KERNEL} ---
```

SIGWINCHは端末サイズ変更などによるシグナル。ERESTART_RESTARTBLOCKはカーネル内部のシステムコール再開処理に関連する値。今回のログではその後もpollが続いている。

## 結論

今回の接続通知では、POLLIN → accept → POLLOUT監視追加 → POLLOUT検出 → send → POLLOUT解除という順序を確認できた。

## 次の実験（未実施）

Client Aで `Hello` を入力し、fd=4のPOLLIN、recvfrom(4)、fd=5のPOLLOUT、sendto(5)を観測する。部分受信・部分送信・低速クライアント・異常切断も別途検証する。
