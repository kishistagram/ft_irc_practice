#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Message.hpp"

#include <vector>
#include <map>
#include <string>
#include <poll.h>       // struct pollfd
#include <netinet/in.h> // struct sockaddr_in
#include <stdint.h>     // uint16_t

class Server
{
private:
    // ================================================================
    // サーバ全体の状態
    //
    // _pollFds は poll() に渡す監視対象の一覧。
    // _clients は接続済みクライアントの状態を fd で引くための一覧。
    // 接続を追加・削除するときは、両方の一覧を整合させる。
    // ================================================================
    int                         _listenFd; // 新規接続を待つソケット
    int                         _nextId;   // ID 採番用
    std::string                 _password; // PASS で照合するサーバのパスワード
    std::vector<struct pollfd>  _pollFds;
    std::map<int, Client>       _clients;

    // ソケットと接続状態を所有する Server のコピーを禁止する。
    Server(const Server &other);
    Server &operator=(const Server &other);

    // ================================================================
    // 1. 待受ソケットの準備
    //
    // socket → setsockopt → bind → listen の順に、
    // 新規接続を受け付けられる状態までソケットを準備する。
    // ================================================================
    void initSocket(uint16_t port);  // 初期化手順全体を進める
    void createSocket();            // socket() で待受用の fd を取得する
    void setReuseAddr();            // SO_REUSEADDR を設定する
    void bindSocket(uint16_t port); // 待受アドレスとポートを関連付ける
    void listenSocket();            // 新規接続の待受を開始する

    // ソケットをノンブロッキングに設定する。
    void setNonBlocking(int fd);

    // ================================================================
    // 2. poll() によるイベント監視
    //
    // events は「今回監視したいイベント」。
    // revents は「実際に発生したイベント」。
    // 監視条件を設定し、poll() の結果を fd ごとの処理に振り分ける。
    // ================================================================
    void registerPollfd(int fd);      // fd を監視一覧に追加する
    void unregisterPollfd(int fd);    // fd を監視一覧から外す
    void setPollEvents();            // 各 fd の events を設定する
    void executePollAndSetRevents(); // poll() を実行してイベントを待つ
    void processRevents();           // 各 fd の revents を見て処理を呼び分ける

    void handleListenEvents(short revents);         // 待受ソケットのイベントを処理する
    void handleClientEvent(int fd, short revents);  // 接続済みソケットのイベントを処理する

    // ================================================================
    // 3. 接続の受付と終了
    //
    // TCP 接続を受け付けた段階で Client を作成する。
    // IRC の登録完了は、そのあと PASS・NICK・USER の処理で判定する。
    // ================================================================
    void acceptClient();    // 新規接続の受付から監視対象への追加までを進める
    int acceptConnection(); // accept() で接続済みソケットの fd を取得する
    void registerClient(int fd, const struct sockaddr_in &addr); // Client を一覧に追加する
    void removeClient(int fd); // 切断する接続の状態を片付ける

    // ================================================================
    // 4. ソケットとのデータのやり取り
    //
    // 受信データは Client の受信バッファへ。
    // 送信データは Client の送信バッファからソケットへ。
    // TCP では、1回の recv() や send() が IRC の1行と対応するとは限らない。
    // ================================================================
    void receiveData(int fd); // 受信したバイト列を蓄積する
    void sendData(int fd);    // 送信バッファを書き出し、未送信分を残す

    // ================================================================
    // 5. IRC メッセージの解析とコマンドの振り分け
    //
    // processMessages() が受信バッファから処理できる行を取り出す。
    // handleCommand() はパース済みの Message を受け取り、
    // 送信元の登録状態とコマンド名に応じてハンドラを呼ぶ。
    // ================================================================
    void processMessages(int fd);
    void handleCommand(int fd, const Message& msg);

    // ================================================================
    // 6. IRC のクライアント登録
    //
    // 各ハンドラは、担当する情報を検証して Client に保存する。
    // 保存に成功したら try_register_() で登録条件を確認する。
    // ================================================================
    void handle_pass_(Client& client, const std::vector<std::string>& params);
    void handle_nick_(Client& client, const std::vector<std::string>& params);
    void handle_user_(Client& client, const std::vector<std::string>& params);

    // パスワード照合・ニックネーム・ユーザー名がそろったら、
    // 登録済みに切り替えて 001 を送信バッファに積む。
    void try_register_(Client &client);

    // クライアントからの PING に対する PONG を組み立てる。
    void handle_ping_(Client &client, const std::vector<std::string> &params);

    // ================================================================
    // 7. 送信バッファへの登録
    //
    // IRC の応答ができた時点で、宛先 Client の送信バッファに積む。
    // 実際のソケット書き込みは POLLOUT 時に sendData() が担当する。
    // ================================================================
    void send_reply_(int fd, const std::string& line); // 1行に CRLF を付けて積む
    void broadcast(int authorFd, const std::string &message); // 複数の接続に配信する

public:
    // 待受の準備を行い、Server が所有する資源を寿命に合わせて管理する。
    Server(uint16_t port, const std::string &password);
    ~Server();

    // イベントループを実行する公開入口。
    void run();
};

#endif