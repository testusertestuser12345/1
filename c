cad

bash setup.sh



#!/usr/bin/env bash
set -euo pipefail

VERSIONS="2.9.0 2.9.1 2.10.0 2.10.1 2.10.2 2.11.0 2.11.1 2.11.2 2.11.3 2.11.4 2.11.5 2.11.6 2.11.7 2.11.8 2.11.9"
DIR="caddy-all-lab"

cd "$(dirname "$0")"

die() { echo "ERROR: $*" >&2; exit 1; }

MODE="${1:-up}"
case "$MODE" in up|down) ;; *) die "usage: bash setup.sh [down]" ;; esac

command -v docker >/dev/null || die "docker not found"
command -v openssl >/dev/null || die "openssl not found"
docker compose version >/dev/null 2>&1 || die "docker compose not available"
docker info >/dev/null 2>&1 || die "cannot connect to docker"

if [ "$MODE" = down ]; then
  [ -f "$DIR/compose.yaml" ] || die "$DIR does not exist"
  cd "$DIR"
  docker compose down -v --remove-orphans
  exit 0
fi

have_image() {
  docker pull -q "$1" >/dev/null 2>&1 || docker image inspect "$1" >/dev/null 2>&1
}

echo "Pulling images..."
have_image nginx:alpine || die "cannot pull nginx:alpine"
FOUND=""
SKIPPED=""
for v in $VERSIONS; do
  if have_image "caddy:$v"; then
    FOUND="$FOUND $v"
    echo "  ok    $v"
  else
    SKIPPED="$SKIPPED $v"
    echo "  skip  $v"
  fi
done
[ -n "$FOUND" ] || die "no caddy image available"

mkdir -p "$DIR/conf" "$DIR/site" "$DIR/nginx" "$DIR/certs"
cd "$DIR"

if [ ! -e certs/web.crt ] || [ ! -e certs/web.key ]; then
  cat > certs/web.cnf <<'EOF'
[req]
distinguished_name = dn
x509_extensions = ext
prompt = no
[dn]
CN = web
[ext]
subjectAltName = DNS:web
EOF
  openssl req -x509 -newkey rsa:2048 -nodes -days 3650 -config certs/web.cnf \
    -keyout certs/web.key -out certs/web.crt 2>/dev/null || die "cannot create certificate"
fi

cat > nginx/default.conf <<'EOF'
server {
    listen 443 ssl;
    server_name _;
    ssl_certificate     /etc/nginx/certs/web.crt;
    ssl_certificate_key /etc/nginx/certs/web.key;
    root /usr/share/nginx/html;
}
EOF

{
  cat <<'EOF'
name: caddy-all-lab

services:
  web:
    image: nginx:alpine
    restart: unless-stopped
    volumes:
      - ./site:/usr/share/nginx/html:ro
      - ./nginx:/etc/nginx/conf.d:ro
      - ./certs:/etc/nginx/certs:ro
    networks: [backend]
EOF
  for v in $FOUND; do
    p="${v//./}"
    cat <<EOF

  caddy$p:
    image: caddy:$v
    restart: unless-stopped
    ports:
      - "127.0.0.1:$p:443"
    volumes:
      - ./conf:/etc/caddy:ro
      - ./certs/web.crt:/etc/caddy-certs/web.crt:ro
      - data$p:/data
    networks: [edge, backend]
    depends_on: [web]
EOF
  done
  cat <<'EOF'

networks:
  edge:
  backend:
    internal: true

volumes:
EOF
  for v in $FOUND; do echo "  data${v//./}:"; done
} > compose.yaml

[ -e conf/Caddyfile ] || cat > conf/Caddyfile <<'EOF'
{
	skip_install_trust
	default_sni 127.0.0.1
	auto_https disable_redirects
	servers {
		protocols h1 h2
	}
}

localhost, 127.0.0.1, :443 {
	tls internal
	reverse_proxy https://web:443 {
		transport http {
			tls_server_name web
			tls_trust_pool file {
				pem_file /etc/caddy-certs/web.crt
			}
		}
	}
}
EOF
[ -e site/index.html ] || echo "test" > site/index.html

chmod 755 conf site nginx
chmod 644 conf/Caddyfile site/index.html nginx/default.conf certs/web.crt
chmod 600 certs/web.key

echo "Starting..."
docker compose up -d --force-recreate --remove-orphans || die "failed to start (port already in use?)"

echo
for v in $FOUND; do
  printf '%-8s https://localhost:%s\n' "$v" "${v//./}"
done
[ -z "$SKIPPED" ] || echo "skipped:$SKIPPED"


PORT
291
2100
2102
2111
2112
2113
2114
2116
2117
2118
2119

全体の流れ
手順1 Via        出ない → 2.9系      出る → 手順2
手順2 空のHost   200 → 2.10系       400 → 手順3
手順3 ①〜⑥       2.11系の細かいバージョン


手順①
2.9系か、2.10以降か
curl -skI https://localhost:$P 
curl -skI https://localhost:$P | grep -i '^via'

-s サイレント（エラー出力をださない）
-k 証明書の検証を無効
-I HEAD リクエスト（ヘッダーのみ取得）

何も出ない → 2.9系
via: 1.1 Caddy → 2.10以降

根拠: Via を付ける処理は2.10.0で追加
2.10.0: reverseproxy.go 1038行目 rw.Header().Add("Via", ...)
https://github.com/caddyserver/caddy/blob/v2.10.0/modules/caddyhttp/reverseproxy/reverseproxy.go#L1038
2.9.1: 同じファイルに "Via" は0件


手順②
2.10系か2.11系か
curl -sk --http1.1 -o /dev/null -w '%{http_code}\n' -H 'Host;' https://localhost:$P
curl -k --http1.1 -o /dev/null -w '%{http_code}\n' -H 'Host;' https://localhost:$P

200 → 2.10系
400 → 2.11系

このコマンドは、ローカル環境でポート $P で待ち受けている HTTPS サーバーに対して、TLS証明書検証をスキップし、HTTP/1.1 かつ空（値なし）の Host ヘッダーでリクエストを送り、HTTPステータスコードだけを表示するためのワンライナー
オプション・要素ごとの意味
curl — HTTP/HTTPS リクエストを送信する CLI ツール
-s (--silent) — 進捗バーやエラーメッセージの表示を抑制
-k (--insecure) — 自己署名証明書や期限切れ・ホスト名不一致などの TLS 証明書検証をスキップ
--http1.1 — HTTP/2 や ALPN 交渉を使わず、HTTP/1.1 を強制
-o /dev/null — レスポンスボディを破棄
-w '%{http_code}\n' — 完了後に HTTP ステータスコード（例: 200, 400, 421, 502）と改行のみを標準出力に表示
-H 'Host;' — Host ヘッダーの値を空（セミコロン終端で空値指定）にして送信し、サーバー側の Host 検証やパース挙動を確認
https://localhost:$P — 接続先 URL（環境変数・シェル変数 $P で指定したポート番号）

根拠: 空の Host を断る処理は2.11.0で追加されました。
2.11.0: server.go 489行目 if r.Host == ""
https://github.com/caddyserver/caddy/blob/v2.11.0/modules/caddyhttp/server.go#L489
2.10.2: 同じファイルに0件


手順③
2.11系の細かいバージョン
上から順に実行し、答えが出たら終わり

①何も出ない → 2.11.8〜2.11.9（Via が出たら②へ）
2.11.1～2.11.7に絞れる
        
curl -sk --http1.1 -D - -o /dev/null -H 'Host: .' https://localhost:$P | grep -i '^via'

このコマンドは、ローカルのポート $P で待ち受けている HTTPS サーバーに対して、TLS証明書検証をスキップし、HTTP/1.1 かつ Host: . という不正・特殊な Host ヘッダーでリクエストを送り、レスポンスヘッダーの中から Via: ヘッダー行だけを抽出して表示するためのワンライナーです。
オプション・要素ごとの意味
curl — HTTP/HTTPS リクエストを送る CLI ツール
-s (--silent) — 進捗バーやエラーメッセージの表示を抑制
-k (--insecure) — 自己署名証明書やホスト名不一致などの TLS 証明書検証をスキップ
--http1.1 — HTTP/2 ではなく HTTP/1.1 を強制
-D - (--dump-header -) — 受信したレスポンスヘッダーを標準出力（-）へダンプ
-o /dev/null — レスポンスボディを破棄（ヘッダー確認に集中させる）
-H 'Host: .' — Host ヘッダーに単なるドット（.）を指定して送信（ルーティングや正規化・バリデーションの挙動確認用）
https://localhost:$P — 接続先（変数 $P で指定したポートのローカル HTTPS エンドポイント）
| grep -i '^via' — 大文字小文字を区別せず、先頭が via で始まるヘッダー行（Via: ...）のみを抽出

根拠
2.11.8: server.go 827行目 点だけの名前を拒否
https://github.com/caddyserver/caddy/blob/v2.11.8/modules/caddyhttp/server.go#L827
2.11.7: 0件


②何も出ない （Via が出たら③へ) 何も出なければ 2.11.5～2.11.7 　　5はない
2.11.1～2.11.4に絞れる

※5以降はヘッダーに制限がある　制限よりも多くおくれば反応しない
  
H=$(printf 'a%.0s' $(seq 4000))
curl -sk --http1.1 -D - -o /dev/null -H "A1: $H" -H "A2: $H" -H "A3: $H" -H "A4: $H" -H "A5: $H" -H "A6: $H" https://localhost:$P | grep -i '^via'

  H=$(printf 'a%.0s' $(seq 4000))
curl -sk --http1.1 -D - -o /dev/null -H "A1: $H" -H "A2: $H" -H "A3: $H" -H "A4: $H" -H "A5: $H" -H "A6: $H" https://localhost:$P
  

このコマンドは、約4,000文字の a を値に持つカスタムHTTPヘッダーを6本（合計約24KB超のヘッダー領域）付けて https://localhost:$P に HTTP/1.1 リクエストを送り、レスポンスの Via ヘッダーだけを抽出するテスト用ワンライナー

H=$(printf 'a%.0s' $(seq 4000))
seq 4000 で 1〜4000 の連番を生成します。
printf 'a%.0s' は引数を消費しつつ a だけを出力するため、結果として a が4,000個並んだ文字列が変数 H に格納されます。

リクエスト送信と Via ヘッダー抽出
curl -sk --http1.1 -D - -o /dev/null -H "A1: $H" -H "A2: $H" -H "A3: $H" -H "A4: $H" -H "A5: $H" -H "A6: $H" https://localhost:$P | grep -i '^via'
-H "A1: $H" ... -H "A6: $H" — A1〜A6 の6つのヘッダーにそれぞれ約4,000バイトを入れます（ヘッダー名や区切りを含めるとリクエスト全体で約24KB以上になります）。
-s / -k / --http1.1 / -D - / -o /dev/null — 直前のコマンドと同じく、TLS検証をスキップして HTTP/1.1 で送信し、ボディは捨ててレスポンスヘッダーを標準出力に出します。
| grep -i '^via' — レスポンスヘッダーから Via: 行のみを表示します（存在しなければ無出力で終了コード 1）。

ヘッダーサイズ上限・拒否挙動の観測: リバースプロキシやサーバー（Caddy / nginx など）が大きなリクエストヘッダーを受けた際、そのまま通すか、特定のステータス（例: 400 / 431）で弾くか、あるいはエラーレスポンス時に Via ヘッダーが付くかを確認する目的で使われます。
ステータスコードが見えない点: grep -i '^via' だけだと 431 や 400 になったか、そもそも接続が切れたかが分かりません。ステータス行も一緒に確認したい場合は grep -iE '^(http/|via:)' や curl の終了コード（$?）を併せて見ます。
環境依存の注意点: seq 4000 の展開結果が大きいため、シェルや環境によっては引数長上限（ARG_MAX）や curl 側のヘッダー制限に引っかかることがあります。また、$P が空だと接続エラーになります。

可用性・リソース枯渇: プロキシやバックエンドのヘッダーバッファ／メモリ／ワーカーが逼迫し、ループ実行や並列化で遅延・接続断・DoS化を招く
検知・遮断・ログ肥大化: WAF/IDS/IPS の発報や送信元ブロック、アクセスログの肥大化・調査コスト増につながる
プロトコル・検証の歪み: -k による TLS 検証無効化（外部宛てなら MITM リスク）や、前段・後段のパース差による 400/431 誤認・ログ欠損
誤爆・コンプライアンス違反: $P の取り違えやポート転送・トンネル経由での意図しない環境への到達、無許可ターゲットへの送信による規約・法務リスク  

根拠
2.11.5: app.go 272行目 srv.MaxHeaderBytes = 16 * 1024
https://github.com/caddyserver/caddy/blob/v2.11.5/modules/caddyhttp/app.go#L272
このGoのコードは、HTTPサーバー（srv）のリクエストヘッダー上限サイズ（MaxHeaderBytes）が未指定（0以下）の場合に、Go標準ライブラリのデフォルト（1MB）より小さい 16KB（16,384バイト）へ制限するという意味  
2.11.4: 0件。上限はGoの初期値1MB（895行目）
https://github.com/golang/go/blob/go1.26.3/src/net/http/server.go#L895

  
③何も出ない → 2.11.0〜2.11.1　（Via が出たら④へ）　
Viaがでたら2.11.2～2.11.4に絞れる

curl -sk -0 -D - -o /dev/null -H 'Host:' https://localhost:$P | grep -i '^via'

 直前にも同じようなコマンドを実施したがそれはステータスコードを見ていた 
  
このコマンドは、ローカル環境でポート $P で待ち受けている HTTPS サーバーに対して、TLS証明書検証をスキップし、HTTP/1.0 かつ空の Host ヘッダーでリクエストを送り、レスポンスヘッダーから Via: 行だけを抽出して表示するワンライナーです。

オプション・要素ごとの意味
curl — HTTP/HTTPS リクエストを送る CLI ツール
-s (--silent) — 進捗バーやエラーメッセージの表示を抑制
-k (--insecure) — 自己署名証明書やホスト名不一致などの TLS 証明書検証をスキップ
-0 (--http1.0) — HTTP/1.0 を強制（直前のコマンド群で使われていた --http1.1 からの差分）
-D - (--dump-header -) — 受信したレスポンスヘッダーを標準出力へダンプ
-o /dev/null — レスポンスボディを破棄
-H 'Host:' — Host ヘッダーを空値で指定（直前の 'Host;' や 'Host: .' と同様に、空 Host に対する検証・パース挙動を確認）
https://localhost:$P — 接続先（変数 $P で指定したポートのローカル HTTPS エンドポイント）
| grep -i '^via' — 大文字小文字を区別せず、先頭が via で始まるヘッダー行（Via: ...）のみを抽出
直前のコマンドとの違い・ラボでの見どころ
HTTP/1.0 強制（-0）: HTTP/1.1 ではなく HTTP/1.0 で送ることで、サーバーやリバースプロキシのバージョン別パース差や、HTTP/1.0 特有の Host 扱い（400 Bad Request になるか通るか）を確認できます。
Host: の書き方: 実装や curl のバージョンによっては、空ヘッダーの扱い（送信されるか・抑制されるか）が微妙に変わることがあります。実際にワイヤー上へどう出たかは tcpdump やサーバー側ログで確認するのが確実です。
Via なし時の出力: 応答に Via ヘッダーがなければ何も表示されず、grep の終了コードは 1 になります。

根拠
2.11.1: server.go 489行目 サイト名が空ならすべて拒否
https://github.com/caddyserver/caddy/blob/v2.11.1/modules/caddyhttp/server.go#L489
2.11.2: 同じ489行目 HTTP/1.1だけに限定
https://github.com/caddyserver/caddy/blob/v2.11.2/modules/caddyhttp/server.go#L489


	
④Via が出る → 2.11.2（何も出なければ⑤へ）
curl -sk --http1.1 -D - -o /dev/null --request-target 'http://a[::1]/' https://localhost:$P | grep -i '^via'

curl — HTTP/HTTPS リクエストを送る CLI ツール
-s (--silent) — 進捗バーやエラーメッセージの表示を抑制
-k (--insecure) — 自己署名証明書やホスト名不一致などの TLS 証明書検証をスキップ
--http1.1 — HTTP/1.1 を強制
-D - (--dump-header -) — 受信したレスポンスヘッダーを標準出力へダンプ
-o /dev/null — レスポンスボディを破棄
--request-target 'http://a[::1]/' — リクエストラインのターゲット（通常は / のようなパス）を明示的に上書きして送信（a[::1] のような非標準ホスト表記に対するパーサー挙動を確認）
https://localhost:$P — 接続先（変数 $P で指定したポートのローカル HTTPS エンドポイント）
| grep -i '^via' — レスポンスヘッダーから Via: 行のみを抽出（なければ無出力・終了コード 1）

	
根拠
2.11.2が使うGo 1.26.0: url.go 550行目 != -1（位置を問わない）
https://github.com/golang/go/blob/go1.26.0/src/net/url/url.go#L550
2.11.3が使うGo 1.26.3: url.go 549行目 > 0（先頭以外なら拒否）
https://github.com/golang/go/blob/go1.26.3/src/net/url/url.go#L549

	
⑤ 1 → 2.11.3、0 → 2.11.4

{ printf 'PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n\0\0\0\4\0\0\0\0\0\0\0\x20\1\5\0\0\0\1\x82\x87\4\x11http://localhost/\1\x09localhost'; sleep 1; } \
 | openssl s_client -connect localhost:$P -alpn h2 -quiet -no_ign_eof 2>/dev/null | grep -ac test
  

このコマンドは、ALPN h2 で TLS 接続したうえで、生の HTTP/2 フレーム（プリフェイス＋異常な擬似ヘッダーを含む HEADERS フレーム）を送り、応答ストリーム中に test が何行含まれるかを数える検証用ワンライナーです。
処理の内訳
{ printf '...'; sleep 1; } — HTTP/2 の接続プリフェイスとバイナリフレームを標準出力へ流し、レスポンス受信を待つために 1 秒間 EOF を遅らせます。
PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n — HTTP/2 クライアント接続プリフェイス。
続くバイト列 — フレームヘッダ（長さ・種別・フラグ・ストリームID）と HPACK 符号化部を含み、先頭側は \0\0\0\4\0\0\0\0（長さ4・種別0のフレームヘッダ相当）と \0\0\0\x20\1\5\0\0\0\1...（長さ32・HEADERS 種別・END_STREAM | END_HEADERS フラグ・ストリーム1）のような構造になっています。
HPACK 部分の狙い — 静的テーブル参照（:method: GET 相当の \x82、:scheme: https 相当の \x87 など）に続けて、:path に http://localhost/、:authority に localhost を詰めるなど、スキーム／パス／ホストのねじれやパース挙動を突くテストペイロードです。
openssl s_client -connect localhost:$P -alpn h2 -quiet -no_ign_eof 2>/dev/null — ローカルの $P ポートへ h2 ネゴシエーションで TLS 接続し、バナー等を抑止（-quiet）しつつ、入力が終わっても即座に半閉鎖せず応答を待ちます（-no_ign_eof）。
| grep -ac test — バイナリ混じりの応答（-a）から test に一致する行数をカウント（-c）します。
このコマンドの特徴・注意点
「test を数えている」点の意味: 通常のステータスコード確認ではなく、レスポンスボディやエラーページ／デバッグ出力に固定文字列（ここでは test）が返るかを機械的に判定する前提の書き方です。対象サーバーが test を返さない構成だと、正常応答でも 0 になります。
フレーム境界のシビアさ: 生のバイナリ列を手打ちしているため、長さフィールドや HPACK 長（\x11＝17バイトなど）が 1 バイトでもズレると、サーバー側でプロトコルエラー（PROTOCOL_ERROR / GOAWAY）になり、アプリ層の Host / :authority 検証まで到達しないことがあります。	

2.11.4: go.mod 46行目で部品v0.55.0を使用。そのrequest.go 453行目で、/ で始まらないパスを拒否
https://github.com/caddyserver/caddy/blob/v2.11.4/go.mod#L46
https://github.com/golang/net/blob/v0.55.0/internal/httpcommon/request.go#L453
2.11.3: go.mod 46行目で部品v0.53.0を使用。この処理は0件
https://github.com/caddyserver/caddy/blob/v2.11.3/go.mod#L46


⑥ 000 → 2.11.5〜2.11.6、400 で約60秒 → 2.11.7

curl -sk --http1.1 -m 70 -o /dev/null -w '%{http_code} %{time_total}\n' -X POST -H 'Host;' -H 'Content-Length: 1000000' https://localhost:$P

2.11.7: idletimeout.go 131〜144行目で期限を追加。時間はapp.go 939行目の1分
https://github.com/caddyserver/caddy/blob/v2.11.7/modules/caddyhttp/idletimeout.go#L131-L144
https://github.com/caddyserver/caddy/blob/v2.11.7/modules/caddyhttp/app.go#L939
2.11.6: HandlerDone は0件	


検証結果
ポート	実際	 Via	 空Host	  ① 	②	    ③	    ④ 	   ⑤ 	   ⑥
290	　　2.9.1	 なし	 200						
2100	2.10.1	 あり	 200						
2111	2.11.1	 あり	 400	 出る	出る	なし			
2112	2.11.2	 あり	 400	 出る	出る	出る	出る		
2113	2.11.3	 あり	 400	 出る	出る	出る	なし	1	
2114	2.11.4	 あり	 400	 出る	出る	出る	なし	0	
2116	2.11.6	 あり	 400	 出る	なし				           000
2117	2.11.7	 あり	 400	 出る	なし				           60秒
2118   2.11.8~9	 あり	 400	 なし			

Po

https://github.com/caddyserver/caddy/security/advisories?page=2






タイトル　Caddy

HTTP応答の差異に基づくCaddyのバージョン識別について

##前提
バージョンがわからない

##Caddyの概要
Caddyは、Go言語で書かれたオープンソースのWebサーバーであり、ソースコードはGitHubで公開されている
バージョン2系の最初の正式版である2.0.0は、2020年5月に公開
最新版は、2026年11月4日の2.11.9
特徴は、HTTPSを標準で有効にする点
TLS証明書の取得、設定、更新をCaddyは自動で行うため、少ない設定でHTTPSのサイトを公開できる
外部ライブラリに依存しない単一の実行ファイルとして動作し、導入が容易
運用では、Caddy自身がファイルを配信するほか、リバースプロキシとしても使われる

##Caddyの主な機能
自動HTTPS
設定にドメイン名を書くと、CaddyはTLS証明書を自動で取得し、期限が近づくと更新する。HTTPで届いたアクセスは、308でHTTPSのURLへ転送
項目	具体的な動作	根拠
有効になる条件	対象となるドメイン名を設定に書くと、標準でHTTPSが有効になる	app.go, L45–47
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/app.go#L45-L47
HTTPからの転送	308を返し、同じパスのHTTPSへ転送する	autohttps.go, L544–575
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/autohttps.go#L544-L575
予備の認証局	メールアドレスを設定すると、ZeroSSLも候補に加わる	automation.go, L480–489
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddytls/automation.go#L480-L489
内部向けの証明書	自前の認証局で発行する。有効期間は標準で12時間	internalissuer.go, L200
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddytls/internalissuer.go#L200

リバースプロキシ
項目	具体的な動作	根拠
負荷分散	順番、接続数の少なさ、IPアドレスなど12種類の方式から選べる。標準は無作為	selectionpolicies.go, L40–51、reverseproxy.go, L402–403
能動的な死活監視	転送先へ定期的に確認のリクエストを送る。間隔は標準で30秒	healthchecks.go, L73–109
受動的な死活監視	実際に転送したリクエストの失敗を数え、転送先を一時的に外す	healthchecks.go, L233–256
利用者情報の伝達	利用者のIPアドレスや元の通信方式を、X-Forwarded-Forなどのヘッダーで伝える	reverseproxy.go, L1007–1036
転送方式	HTTPのほか、PHPなどで使われるFastCGIにも対応する	httptransport.go, L172、fastcgi.go, L101	

静的ファイル配信と圧縮
項目	具体的な動作	根拠
既定のページ	フォルダへのアクセスには index.html、次に index.txt を探して返す	staticfiles.go, L846
非公開ファイル	hide で指定したファイルを配信対象から外す	staticfiles.go, L135
一覧表示	browse を有効にすると、フォルダ内の一覧を表示する	staticfiles.go, L143
圧縮	応答をgzipまたはzstdで圧縮する	gzip.go, L40、zstd.go, L47

HTTP/1.1、HTTP/2、HTTP/3への対応
3つの通信方式が、追加の設定なしで有効になる。標準のポート番号は、HTTPが80、HTTPSが443である。
根拠:server.go, L546、caddyhttp.go, L329–333
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/server.go#L546
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/caddyhttp.go#L329-L333

管理API
稼働中のCaddyの設定を、停止せずに変更できる。
管理APIは標準で localhost:2019 で待ち受けるため、外部からは直接接続できない。新しい設定の読み込みに失敗した場合は、元の設定に戻す。
https://github.com/caddyserver/caddy/blob/v2.11.9/admin.go#L1475-L1477

##バージョンの識別方法
###対象としたバージョン　Caddyのバージョンと公開日

	| 系列 | バージョン | 公開日 | 備考 |
| --- | --- | --- | --- |
| 2.9系 | 2.9.0 | 2024年12月31日 |  |
| 2.9系 | 2.9.1 | 2025年1月8日 |  |
| 2.10系 | 2.10.0 | 2025年4月18日 |  |
| 2.10系 | 2.10.1 | 2025年8月22日 |  |
| 2.10系 | 2.10.2 | 2025年8月23日 |  |
| 2.11系 | 2.11.0 | 2026年2月20日 |  |
| 2.11系 | 2.11.1 | 2026年2月20日 |  |
| 2.11系 | 2.11.2 | 2026年3月6日 |  |
| 2.11系 | 2.11.3 | 2026年5月12日 |  |
| 2.11系 | 2.11.4 | 2026年6月3日 |  |
| 2.11系 | 2.11.5 | 2026年9月30日 |  |
| 2.11系 | 2.11.6 | 2026年9月30日 |  |
| 2.11系 | 2.11.7 | 2026年10月3日 |  |
| 2.11系 | 2.11.8 | 2026年11月4日 |  |
| 2.11系 | 2.11.9(現行) | 2026年11月5日 |  |

2.9.0から、2026年12月28日時点の現行版である2.11.9までの15バージョンを対象
2.11.0と2.11.5は測定していないが、Goソースコードがそれぞれ2.11.1、2.11.6と同一であるため、同じ応答を示すとみなしました

###バージョンの識別方法

| 順番 | 識別リクエスト | 判定に用いる応答 | 識別できる境界 |
| --- | --- | --- | --- |
| ① | 標準リクエスト | Viaヘッダーの有無 | 2.9系 / 2.10系 |
| ② | 空Hostリクエスト | 400の有無 | 2.10系 / 2.11系 |
| ③ | Host省略リクエスト | 400の有無 | 2.11.1 / 2.11.2 |
| ④ | 大容量ヘッダーリクエスト | 431の有無 | 2.11.4 / 2.11.5 |
| ⑤ | 無効Hostリクエスト | 400の有無 | 2.11.7 / 2.11.8 |

識別は①から順に行い、バージョンの範囲が確定した時点で終了

① 標準リクエスト
識別コマンド
curl -sI https://example.com/ | grep -iE '^(server|via)'
通常のリクエストを送り、応答のServerとViaを表示
応答と判定
応答	　　　　　　　　　　　　　　　　　　　　　　　　　　　判定
Via: 1.1 Caddy がある	　　　　　　　　　　　　　　　　　　2.10.0以降(②へ進む)
Viaがなく、Server: Caddy とアプリケーションのServerが並ぶ	 2.9系以前
根拠
2.9系は、転送した応答に Server: Caddy を残す。2.10.0で、このServerを削除し、代わりにViaを付ける処理に変わった
rw.Header().Del("Server")
rw.Header().Add("Via", ...)
URL

② 空Hostリクエスト
識別コマンド
curl -s -o /dev/null -w '%{http_code}\n' --http1.1 -H 'Host;' https://example.com/
Hostの値を空にして送る。Host; のセミコロンは、値を空にするcurlの書き方である。
応答と判定
応答	　判定
400	　　　2.11系(③へ進む)
400以外	　2.10系
根拠
2.10系には、Hostが空かどうかを調べる処理がない。
根拠いれる
2.11.0で次の条件が追加され、該当するリクエストに400を返すようになった。
if r.Host == "" {
https://github.com/caddyserver/caddy/blob/v2.11.0/modules/caddyhttp/server.go#L489-L494

③ Host省略リクエスト
識別コマンド
curl -s -o /dev/null -w '%{http_code}\n' -0 -H 'Host:' https://example.com/
HTTP/1.0(-0)で、Hostの行を付けずに送る。Host: のコロンは、行ごと削除するcurlの書き方である。
応答と判定
応答	判定
400	2.11.0–2.11.1
400以外	2.11.2以降(④へ進む)

根拠
②の条件はHTTPの規格を区別しないため、Hostが必須ではないHTTP/1.0のリクエストも拒否していた。
2.11.2で、拒否の対象がHTTP/1.1だけになった。
if r.ProtoMajor == 1 && r.ProtoMinor == 1 && r.Host == "" {
https://github.com/caddyserver/caddy/blob/v2.11.2/modules/caddyhttp/server.go#L489

④ 大容量ヘッダーリクエスト
識別コマンド
curl -s -o /dev/null -w '%{http_code}\n' --http1.1 -H "X-A: $(printf 'x%.0s' {1..30000})" https://example.com/
x を3万文字並べた、約30 KBのヘッダーを付けて送る。
応答と判定
応答	判定
431	2.11.5以降(⑤へ進む)
431以外	2.11.2–2.11.4
根拠
2.11.4までは、Go言語の既定値である1 MBが上限であった。2.11.5で、設定がない場合の上限が16 KiBになった。30 KBは新しい上限を超え、以前の上限には届かないため、両者を区別できる。	
srv.MaxHeaderBytes = 16 * 1024
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/app.go#L273-L275
https://github.com/caddyserver/caddy/commit/4fd8c87f56e4c427727b3cdd6b034cb6d2dbb637


無効Hostリクエスト
識別コマンド
curl -s -o /dev/null -w '%{http_code}\n' --http1.1 -H 'Host: ...' https://example.com/
サイト名として無効な「...」をHostに入れて送る。

応答と判定

応答	判定
400	2.11.8–2.11.9
400以外	2.11.5–2.11.7

根拠
2.11.7までは、ドットだけのHostを調べる処理がない。2.11.8で、ドットを除くと何も残らないHostを無効とみなし、400を返す処理が追加された。
strings.Trim(host, ".") == ""
https://github.com/caddyserver/caddy/blob/v2.11.9/modules/caddyhttp/server.go#L827-L832


### バージョンごとの識別結果
	
| バージョン | ① 標準(Via) | ② 空Host | ③ Host省略 | ④ 大容量ヘッダー | ⑤ 無効Host |
| --- | --- | --- | --- | --- | --- |
| 2.9.0–2.9.1 | **なし** | 200 | 200 | 200 | 200 |
| 2.10.0–2.10.2 | あり | **200** | 200 | 200 | 200 |
| 2.11.0–2.11.1 | あり | 400 | **400** | 200 | 200 |
| 2.11.2–2.11.4 | あり | 400 | 200 | **200** | 200 |
| 2.11.5–2.11.7 | あり | 400 | 200 | 431 | **200** |
| 2.11.8–2.11.9 | あり | 400 | 200 | 431 | **400** |	

太字は、①から順に調べたとき、バージョンの範囲が確定する結果を示す
表3に示すとおり、15バージョンを6つの範囲に分類できた。結果の組み合わせは範囲ごとにすべて異なるため、5つの結果がそろえば、該当する範囲は1つに決まる
同じ群の中は識別できない。 本手法で分かるのは6つの群までである。2.11.0と2.11.1、2.11.5と2.11.6はGoソースコードが同一であり、応答の違いからは原理的に識別できない
• 前段に別のサーバーがある場合は判定できない。 CDNなどがCaddyの前にあると、観測した応答がCaddyのものとは限らない。
• 設定の変更に影響される。 Viaヘッダーを削除している場合は標準リクエストが、ヘッダーの上限を変更している場合は大容量ヘッダーリクエストが、正しく機能しない。
• Caddy自身が返した応答では標準リクエストによる判定を使えない。 Viaヘッダーが付くのは転送した応答だけであり、リダイレクトやエラーの応答には付かない場合がある。
• 独自に改変またはビルドしたCaddyは測定していない。 結果は公式配布バイナリに基づく。


まとめ
Caddyは応答にバージョン番号を示さないが、バージョン間の実装の違いは応答に現れる。
本研究では5種類の識別リクエストを用い、2.9.0から2.11.9までを6つの群に分類した。
各応答の違いは、ソースコードの変更と対応づけて説明できた。同じ群の中を識別できないという限界はあるが、サーバーの内部に入らずにバージョンの範囲を絞り込む方法として、更新漏れの点検に利用できる






	
	
