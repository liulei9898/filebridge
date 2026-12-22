[简体中文](README.md) | [English](README.en.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

# FileBridge（ファイルブリッジ）

[![Release](https://img.shields.io/github/v/release/liulei9898/filebridge?label=release&color=2f6feb&logo=github)](https://github.com/liulei9898/filebridge/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/liulei9898/filebridge/total?color=2f6feb)](https://github.com/liulei9898/filebridge/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-0f7b4f)](https://github.com/liulei9898/filebridge/releases)
[![License](https://img.shields.io/badge/license-MIT-2f6feb)](LICENSE)

Windows デスクトップ向けの SFTP ファイル転送ツールです。ローカルとリモートサーバー（Linux、Windows Server など）の間で、ドラッグ＆ドロップによるアップロード、ダウンロード、ファイル管理を行います。クライアントは Windows 10/11 x64 で動作し、サーバー側は標準の SSH/SFTP サービスを提供していれば十分です。**Linux（Ubuntu/CentOS/Debian）と Windows Server（OpenSSH）はいずれも実機で検証済みです**。**C++ / Qt 5** で実装し、転送層には **libssh2** を使用しています。単一ファイルのグリーン配置で、Python などのランタイムは不要です。

[![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?logo=cplusplus&logoColor=white)](#)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52?logo=qt&logoColor=white)](#)
[![libssh2](https://img.shields.io/badge/libssh2-SFTP-6b7c93)](#)

## 機能

- **2 ペイン画面**：左がローカルディレクトリ、右がリモートディレクトリで、パスバーに直接入力して移動できます
- **多言語 UI**：簡体字中国語 / English / 日本語 / 한국어。ツールバーの言語ボタンで切り替えると自動再起動後に反映されます。`--lang en` 起動引数を使うか、システム言語に追従させることもできます
- **ドラッグ＆ドロップ転送**：ローカルのファイル/フォルダーを右ペインへドラッグするとアップロード（フォルダーは自動的に再帰作成）、リモートのファイルを左ペインへドラッグするとダウンロードします。Windows エクスプローラーから直接ドラッグすることもできます
- **サーバー側のファイル管理**：新規ファイル、新規フォルダー、名前の変更、切り取り/貼り付けによる移動、再帰削除、更新、親ディレクトリ
- **大容量ファイルの進捗表示**：256 KB 単位でリアルタイムに更新し、現在のファイル、転送済み/総量、パーセントを表示します。途中でキャンセルできます
- **レジューム転送**：「ファイルサイズ + 更新日時」で判定し、中断した位置から自動的に再開します。完了済みのファイルは自動的にスキップされます
- **強制上書き**：`Shift` を押しながらアップロード/ダウンロードすると、レジュームとスキップの判定を無視して必ず先頭から上書きします
- **単一インスタンス実行**：二重に起動しても 2 つ目のウィンドウは開かず、既存のウィンドウを呼び出します
- **トレイへの最小化**：最小化するとトレイに常駐し、アイコンのダブルクリックで復元、トレイメニューから終了できます
- **ホストフィンガープリント検証**：初回接続時にサーバーのフィンガープリントを記録し、以降に変化があると警告します（中間者攻撃の防止）

## 対応サーバー

クライアントは標準の SSH/SFTP のみに依存し、特定のオペレーティングシステムに縛られません。サーバー側はいずれかを選択してください：

| サーバー OS | 説明 |
|---|---|
| Linux（Ubuntu / CentOS / Debian / Alma など） | OpenSSH に SFTP サブシステムが付属しているため、そのまま使用できます |
| Windows Server 2019 / 2022、Windows 10 / 11 | 組み込みの「OpenSSH サーバー」オプション機能を有効にするだけです（PowerShell：`Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0`）。その後 `Start-Service sshd` を実行します |
| サードパーティ製 SFTP サーバー | Bitvise、Cerberus、FreeSSHd などの標準実装も同様に使用できます |

Windows サーバーでは次の点が異なります：

- リモートパスはドライブレター形式 `/C:/Users/<ユーザー名>` を使用し、接続後はそのアカウントのホームディレクトリに自動的に移動します
- パーミッション列には OpenSSH がエミュレートした Unix パーミッションビットが表示され、Windows ACL を表すものではありません
- ユーザーディレクトリ内の互換用ディレクトリ（`Application Data`、`Cookies`、`Local Settings`、`My Documents` など）はシステムの junction であり、OpenSSH の対応が不完全なため、一部のディレクトリには入れない場合があります

## 操作とショートカット

| 操作 | 入口 |
|---|---|
| 接続 / 切断 | ツールバーの「接続」「切断」、`Ctrl+N` で接続ダイアログを開きます |
| アップロード / ダウンロード | ツールバーのボタン、ドラッグ＆ドロップ、リモートファイルのダブルクリックでダウンロード |
| ローカルディレクトリの参照 | ローカル側パスボックスの右にある参照ボタン、`Ctrl+B` |
| 新規フォルダー / 新規ファイル | ツールバー / 右クリックメニュー |
| 名前の変更 / 削除 | ツールバー / 右クリックメニュー（削除は複数選択とフォルダーの再帰削除に対応） |
| 移動 | 右クリックの「切り取り」→ 移動先ディレクトリで右クリック「現在のディレクトリに貼り付け」。または一覧内のフォルダー行へドラッグ |
| 更新 / 親ディレクトリ | ツールバー、`F5` で更新 |
| 強制上書き | `Shift` + 「アップロード/ダウンロード」をクリック、またはドラッグ時に `Shift` を押す |

## 転送ルール

| 転送先と転送元の関係 | 動作 |
|---|---|
| 転送先が存在しない | 先頭から転送 |
| 転送先がより小さい（中断の残り） | レジューム転送 |
| サイズが同じで転送先の日時が転送元より早くない（許容差 2 秒） | スキップし、転送しない |
| サイズが同じだが転送先の日時がより早い | 古いファイルとみなし、先頭から上書き |
| 転送先がより大きい | 先頭から上書き |
| 転送のキャンセルまたは通信断 | 転送済みの部分を保持し、次回続きから再開できます |

## ビルド

### 依存関係

- Visual Studio 2022（MSVC x64）と CMake ≥ 3.20
- Qt 5.12+（Widgets、Network モジュール）
- libssh2 スタティックライブラリ（WinCNG バックエンド、サードパーティ製 DLL への依存なし）

### コンパイル

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=<Qt5 インストール先> ^
      -DLIBSSH2_ROOT=<libssh2 インストール先>
cmake --build build --config Release
```

生成物は `build/Release/FileBridge.exe` です。

### パッケージ化とリリース

exe をリリース用ディレクトリにコピーし、Qt 付属のツールでランタイムライブラリを揃えます：

```bash
windeployqt --release --no-translations --no-opengl-sw <リリース先>/FileBridge.exe
```

リリースディレクトリをまとめて配布すればそのまま実行できます（Qt ランタイムライブラリを含みます）。

> 注意：`windeployqt` は Qt 自身の外部依存をコピーしません。Qt を conda や MSYS2 から導入した場合、`Qt5Network` には `libssl-3-x64.dll` と `libcrypto-3-x64.dll` も必要です。また `FileBridge.exe` は MSVC ランタイム `MSVCP140.dll`、`MSVCP140_1.dll`、`MSVCP140_2.dll`、`VCRUNTIME140.dll`、`VCRUNTIME140_1.dll` に依存します。いずれかが欠けると、他の PC では「xxx.dll が見つかりません」で起動できません。これらはすべて配布パッケージに含まれているので、exe だけでなく**フォルダーごと**コピーしてください。

## 設定とセキュリティ

- 接続パラメーター、ホストフィンガープリント、最後に開いていたローカルディレクトリはレジストリ `HKCU\Software\FileBridge\FileBridge` に保存されます
- 「パスワードを記憶」は**ローカルに平文で保存**されます。個人の PC でのみ使用し、共用マシンではチェックを入れないでください
- 初回接続時にサーバーのホスト公開鍵フィンガープリントを記録し、フィンガープリントが変化した場合はダイアログで通知します
- 本プログラムはデータを収集せず、アップロードも行いません

## ディレクトリ構成

```
├─ CMakeLists.txt        # ビルドスクリプト（Qt5 + libssh2）
├─ res/                  # アイコン、リソースマニフェスト、Windows バージョン情報
│  ├─ app.ico            # マルチサイズのアプリケーションアイコン
│  ├─ app.rc             # アイコン + VERSIONINFO
│  ├─ icons/             # UI 用ライナーアイコン（SVG）
│  └─ resources.qrc
└─ src/
   ├─ main.cpp           # エントリーポイント：スタイル、単一インスタンス制御
   ├─ mainwindow.*       # メインウィンドウ：2 ペイン、ツールバー、ドラッグ＆ドロップ、トレイ、転送進捗
   ├─ fileview.*         # ドラッグ＆ドロップ対応のファイル一覧ビュー
   ├─ connectdialog.*    # 接続ダイアログ
   ├─ sftpsession.*      # SFTP プロトコル層：ディレクトリ一覧、アップロード/ダウンロード、レジューム、ファイル操作
   ├─ sshworker.*        # ワーカースレッド：タスクキュー、キャンセル、進捗コールバック
   └─ entrytablemodel.*  # ファイル一覧のデータモデル
```

## 既知の制限

- レジュームはファイルサイズと更新日時に基づいて判定し、内容のハッシュ検証は行いません
- レジューム転送はサーバーが `sftp_seek64` をサポートしている必要があります（OpenSSH はすべて対応）
- パスワード認証の SFTP のみに対応しており、鍵認証とプロキシは未対応です
- Windows デスクトップのみを対象としており、その他のプラットフォームには対応していません

## ライセンス

[MIT](LICENSE)