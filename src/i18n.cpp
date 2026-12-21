#include "i18n.h"

#include <QCoreApplication>
#include <QHash>
#include <QLocale>
#include <QSettings>

namespace {

// 一条文案：中文原文 + 三种译文
struct Entry {
    const char* zh;
    const char* en;
    const char* ja;
    const char* ko;
};

const Entry kEntries[] = {
    // 语言名与切换相关
    { "语言", "Language", "言語", "언어" },
    { "简体中文", "Chinese (Simplified)", "簡体字中国語", "중국어(간체)" },
    { "English", "English", "英語", "영어" },
    { "日本語", "Japanese", "日本語", "일본어" },
    { "한국어", "Korean", "韓国語", "한국어" },
    { "切换语言后程序会自动重启", "The app will restart after switching language",
      "言語を切り替えるとアプリが再起動します", "언어를 전환하면 앱이 다시 시작됩니다" },

    // 主窗口：标题、托盘与品牌区
    { "FileBridge 文件桥 · 服务器文件传输", "FileBridge · Server file transfer",
      "FileBridge · サーバーファイル転送", "FileBridge · 서버 파일 전송" },
    { "文件桥", "File Bridge", "ファイルブリッジ", "파일 브리지" },
    { "FileBridge 仍在后台运行", "FileBridge is still running in the background",
      "FileBridge はバックグラウンドで実行中です", "FileBridge가 백그라운드에서 실행 중입니다" },
    { "已最小化到托盘，双击图标可恢复窗口。", "Minimized to the tray. Double-click the icon to restore the window.",
      "トレイに最小化しました。アイコンをダブルクリックするとウィンドウが復元します。",
      "트레이로 최소화되었습니다. 아이콘을 두 번 클릭하면 창이 복원됩니다." },
    { "显示主窗口", "Show main window", "メインウィンドウを表示", "기본 창 표시" },
    { "退出", "Quit", "終了", "종료" },

    // 主窗口：工具栏动作
    { "主工具栏", "Main toolbar", "メインツールバー", "기본 도구 모음" },
    { "连接", "Connect", "接続", "연결" },
    { "连接远程服务器 (Ctrl+N)", "Connect to a remote server (Ctrl+N)",
      "リモートサーバーに接続 (Ctrl+N)", "원격 서버에 연결 (Ctrl+N)" },
    { "断开", "Disconnect", "切断", "연결 해제" },
    { "断开当前连接", "Disconnect the current session", "現在の接続を切断", "현재 연결 해제" },
    { "上传", "Upload", "アップロード", "업로드" },
    { "把左侧选中的文件/文件夹上传到当前远程目录 (Ctrl+U)\n按住 Shift 点击 = 强制覆盖",
      "Upload the selected files/folders on the left to the current remote directory (Ctrl+U)\n"
      "Hold Shift while clicking = force overwrite",
      "左側で選択したファイル/フォルダーを現在のリモートディレクトリにアップロードします (Ctrl+U)\n"
      "Shift を押しながらクリック = 強制上書き",
      "왼쪽에서 선택한 파일/폴더를 현재 원격 디렉터리에 업로드합니다 (Ctrl+U)\n"
      "Shift 키를 누른 채 클릭 = 강제 덮어쓰기" },
    { "下载", "Download", "ダウンロード", "다운로드" },
    { "把右侧选中的文件/文件夹下载到当前本地目录 (Ctrl+D)\n按住 Shift 点击 = 强制覆盖",
      "Download the selected files/folders on the right to the current local directory (Ctrl+D)\n"
      "Hold Shift while clicking = force overwrite",
      "右側で選択したファイル/フォルダーを現在のローカルディレクトリにダウンロードします (Ctrl+D)\n"
      "Shift を押しながらクリック = 強制上書き",
      "오른쪽에서 선택한 파일/폴더를 현재 로컬 디렉터리에 다운로드합니다 (Ctrl+D)\n"
      "Shift 키를 누른 채 클릭 = 강제 덮어쓰기" },
    { "新建文件夹", "New folder", "新しいフォルダー", "새 폴더" },
    { "在当前目录新建文件夹", "Create a folder in the current directory",
      "現在のディレクトリにフォルダーを作成します", "현재 디렉터리에 폴더를 만듭니다" },
    { "新建文件", "New file", "新しいファイル", "새 파일" },
    { "在当前目录新建一个空文件", "Create an empty file in the current directory",
      "現在のディレクトリに空のファイルを作成します", "현재 디렉터리에 빈 파일을 만듭니다" },
    { "剪切", "Cut", "切り取り", "잘라내기" },
    { "剪切远程文件/文件夹，再到目标目录粘贴即完成移动",
      "Cut remote files/folders, then paste in the target directory to move them",
      "リモートのファイル/フォルダーを切り取り、移動先のディレクトリで貼り付けると移動できます",
      "원격 파일/폴더를 잘라낸 뒤 대상 디렉터리에서 붙여넣으면 이동됩니다" },
    { "粘贴到当前目录", "Paste into current directory", "現在のディレクトリに貼り付け",
      "현재 디렉터리에 붙여넣기" },
    { "重命名", "Rename", "名前の変更", "이름 바꾸기" },
    { "重命名选中的文件/文件夹", "Rename the selected files/folders",
      "選択したファイル/フォルダーの名前を変更します", "선택한 파일/폴더의 이름을 바꿉니다" },
    { "删除", "Delete", "削除", "삭제" },
    { "删除选中的文件/文件夹（文件夹递归删除）",
      "Delete the selected files/folders (folders are deleted recursively)",
      "選択したファイル/フォルダーを削除します (フォルダーは再帰的に削除)",
      "선택한 파일/폴더를 삭제합니다 (폴더는 재귀적으로 삭제)" },
    { "刷新", "Refresh", "更新", "새로 고침" },
    { "刷新当前目录 (F5)", "Refresh the current directory (F5)", "現在のディレクトリを更新 (F5)",
      "현재 디렉터리 새로 고침 (F5)" },
    { "上级目录", "Parent directory", "上位ディレクトリ", "상위 디렉터리" },
    { "返回上级目录", "Go to parent directory", "上位ディレクトリに戻る", "상위 디렉터리로 이동" },
    { "日志", "Log", "ログ", "로그" },
    { "显示/隐藏传输日志", "Show/hide the transfer log", "転送ログの表示/非表示",
      "전송 로그 표시/숨기기" },
    { "皮肤", "Theme", "テーマ", "테마" },
    { "切换深色/浅色皮肤", "Switch between dark and light theme", "ダーク/ライトテーマを切り替え",
      "다크/라이트 테마 전환" },

    // 主窗口：面板与空状态
    { "尚未连接服务器", "Not connected to a server", "サーバーに接続していません",
      "서버에 연결되지 않았습니다" },
    { "填写主机地址与账号后，即可在线浏览、上传与下载文件",
      "Enter the host and account to browse, upload and download files online",
      "ホストとアカウントを入力すると、オンラインでファイルの閲覧・アップロード・ダウンロードができます",
      "호스트와 계정을 입력하면 온라인으로 파일을 탐색하고 업로드/다운로드할 수 있습니다" },
    { "连接服务器", "Connect to server", "サーバーに接続", "서버에 연결" },
    { "远程服务器", "Remote server", "リモートサーバー", "원격 서버" },
    { "本地电脑", "Local computer", "ローカルコンピューター", "로컬 컴퓨터" },
    { "连接后显示远程目录，例如 /root", "Remote path shown after connecting, e.g. /root",
      "接続後にリモートディレクトリを表示します (例: /root)",
      "연결 후 원격 디렉터리가 표시됩니다 (예: /root)" },
    { "浏览本地文件夹 (Ctrl+B)", "Browse local folders (Ctrl+B)", "ローカルフォルダーを参照 (Ctrl+B)",
      "로컬 폴더 찾아보기 (Ctrl+B)" },

    // 主窗口：状态栏与连接状态
    { "就绪", "Ready", "準備完了", "준비됨" },
    { "未连接", "Not connected", "未接続", "연결 안 됨" },
    { "连接中…", "Connecting…", "接続しています…", "연결 중…" },
    { "已连接", "Connected", "接続済み", "연결됨" },
    { "本地 %1 项 · 远程 %2 项", "Local %1 · Remote %2", "ローカル %1 件 · リモート %2 件",
      "로컬 %1개 · 원격 %2개" },
    { "正在连接 %1@%2 …", "Connecting to %1@%2…", "%1@%2 に接続しています…", "%1@%2에 연결하는 중…" },
    { "已连接 %1@%2", "Connected to %1@%2", "%1@%2 に接続しました", "%1@%2에 연결되었습니다" },
    { "远程主目录：%1", "Remote home directory: %1", "リモートホームディレクトリ: %1",
      "원격 홈 디렉터리: %1" },
    { "连接失败", "Connection failed", "接続に失敗しました", "연결 실패" },
    { "连接失败：%1", "Connection failed: %1", "接続に失敗しました: %1", "연결 실패: %1" },
    { "已断开连接", "Disconnected", "接続を切断しました", "연결이 해제되었습니다" },
    { "已切换到深色皮肤", "Switched to dark theme", "ダークテーマに切り替えました",
      "다크 테마로 전환했습니다" },
    { "已切换到浅色皮肤", "Switched to light theme", "ライトテーマに切り替えました",
      "라이트 테마로 전환했습니다" },
    { "链接", "Link", "リンク", "링크" },
    { "本地目录不存在：%1", "Local directory does not exist: %1",
      "ローカルディレクトリが存在しません: %1", "로컬 디렉터리가 존재하지 않습니다: %1" },

    // 主窗口：主机指纹确认
    { "主机指纹变化", "Host key changed", "ホスト鍵が変更されました", "호스트 키가 변경되었습니다" },
    { "服务器 %1 的主机指纹与本机记录不一致。\n\n本机记录：%2\n当前指纹：%3\n\n"
      "可能是服务器重装系统，也可能是网络被劫持。是否继续连接？",
      "The host key of server %1 does not match the record on this computer.\n\n"
      "Saved: %2\nCurrent: %3\n\n"
      "The server may have been reinstalled, or the network may be hijacked. Continue connecting?",
      "サーバー %1 のホスト鍵がこのコンピューターの記録と一致しません。\n\n"
      "保存済み: %2\n現在: %3\n\n"
      "サーバーの再インストールか、通信の傍受が考えられます。接続を続行しますか？",
      "서버 %1의 호스트 키가 이 컴퓨터에 기록된 값과 일치하지 않습니다.\n\n"
      "기록된 값: %2\n현재 값: %3\n\n"
      "서버 재설치 또는 네트워크 탈취 가능성이 있습니다. 계속 연결하시겠습니까?" },
    { "已取消连接：主机指纹不匹配", "Connection cancelled: host key mismatch",
      "接続を中止しました: ホスト鍵が一致しません", "연결 취소: 호스트 키가 일치하지 않습니다" },

    // 主窗口：上传 / 下载与拖拽
    { "请先在左侧选择要上传的文件或文件夹",
      "Select the files or folders to upload on the left first",
      "先に左側でアップロードするファイルまたはフォルダーを選択してください",
      "먼저 왼쪽에서 업로드할 파일이나 폴더를 선택하세요" },
    { "请先在右侧选择要下载的文件或文件夹",
      "Select the files or folders to download on the right first",
      "先に右側でダウンロードするファイルまたはフォルダーを選択してください",
      "먼저 오른쪽에서 다운로드할 파일이나 폴더를 선택하세요" },
    { "尚未连接服务器，无法上传", "Not connected to a server, cannot upload",
      "サーバーに接続していないためアップロードできません",
      "서버에 연결되어 있지 않아 업로드할 수 없습니다" },
    { "正在覆盖上传 %1 个项目到 %2 …", "Overwriting and uploading %1 items to %2…",
      "%1 個の項目を %2 に上書きアップロードしています…",
      "%1개 항목을 %2에 덮어쓰며 업로드하는 중…" },
    { "正在上传 %1 个项目到 %2 …", "Uploading %1 items to %2…",
      "%1 個の項目を %2 にアップロードしています…", "%1개 항목을 %2에 업로드하는 중…" },
    { "正在覆盖下载 %1 个项目到 %2 …", "Overwriting and downloading %1 items to %2…",
      "%1 個の項目を %2 に上書きダウンロードしています…",
      "%1개 항목을 %2에 덮어쓰며 다운로드하는 중…" },
    { "正在下载 %1 个项目到 %2 …", "Downloading %1 items to %2…",
      "%1 個の項目を %2 にダウンロードしています…", "%1개 항목을 %2에 다운로드하는 중…" },
    { "正在为拖出准备文件副本…", "Preparing file copies for dragging out…",
      "ドラッグアウト用のファイルコピーを準備しています…",
      "드래그 아웃용 파일 복사본을 준비하는 중…" },
    { "拖出失败：未能准备文件副本", "Drag out failed: could not prepare file copies",
      "ドラッグアウトに失敗しました: ファイルコピーを準備できません",
      "드래그 아웃 실패: 파일 복사본을 준비하지 못했습니다" },
    { "已准备 %1 个副本，可复制到目标位置", "Prepared %1 copies, ready to copy to the target",
      "%1 個のコピーを準備しました。移動先にコピーできます",
      "%1개의 복사본을 준비했습니다. 대상 위치에 복사할 수 있습니다" },
    { "%1 个项目", "%1 items", "%1 個の項目", "%1개 항목" },

    // 主窗口：新建 / 重命名 / 删除 / 移动
    { "文件夹名称：", "Folder name:", "フォルダー名:", "폴더 이름:" },
    { "文件名：", "File name:", "ファイル名:", "파일 이름:" },
    { "新建文件.txt", "New file.txt", "新しいファイル.txt", "새 파일.txt" },
    { "新建失败", "Create failed", "作成に失敗しました", "생성 실패" },
    { "无法创建文件夹：%1", "Cannot create folder: %1", "フォルダーを作成できません: %1",
      "폴더를 만들 수 없습니다: %1" },
    { "无法创建文件：%1", "Cannot create file: %1", "ファイルを作成できません: %1",
      "파일을 만들 수 없습니다: %1" },
    { "文件已存在：%1", "File already exists: %1", "ファイルは既に存在します: %1",
      "파일이 이미 존재합니다: %1" },
    { "已创建本地文件 %1", "Created local file %1", "ローカルファイル %1 を作成しました",
      "로컬 파일 %1을(를) 만들었습니다" },
    { "已删除本地 %1 个项目", "Deleted %1 local items", "ローカルの %1 個の項目を削除しました",
      "로컬 항목 %1개를 삭제했습니다" },
    { "剪切/移动用于服务器文件，本地请直接拖动",
      "Cut/move works for server files; drag local files directly",
      "切り取り/移動はサーバーファイル用です。ローカルは直接ドラッグしてください",
      "잘라내기/이동은 서버 파일용입니다. 로컬은 직접 드래그하세요" },
    { "请先在右侧选择要移动的文件或文件夹",
      "Select the files or folders to move on the right first",
      "先に右側で移動するファイルまたはフォルダーを選択してください",
      "먼저 오른쪽에서 이동할 파일이나 폴더를 선택하세요" },
    { "已剪切 %1 项，请进入目标目录后右键“粘贴到当前目录”",
      "Cut %1 items. Open the target directory, right-click and choose "
      "\"Paste into current directory\"",
      "%1 件を切り取りました。移動先のディレクトリで右クリックし「現在のディレクトリに貼り付け」を選んでください",
      "%1개 항목을 잘라냈습니다. 대상 디렉터리에서 마우스 오른쪽 버튼을 누르고 "
      "\"현재 디렉터리에 붙여넣기\"를 선택하세요" },
    { "剪贴板为空：请先在右侧右键“剪切”要移动的项目",
      "Clipboard is empty: right-click the items to move on the right and choose \"Cut\"",
      "クリップボードが空です: 右側で移動する項目を右クリックし「切り取り」を選んでください",
      "클립보드가 비어 있습니다: 오른쪽에서 이동할 항목을 마우스 오른쪽 버튼으로 클릭하고 "
      "\"잘라내기\"를 선택하세요" },
    { "正在移动到 %1 …", "Moving to %1…", "%1 に移動しています…", "%1(으)로 이동하는 중…" },
    { "请选择一个项目后再重命名", "Select a single item to rename",
      "名前を変更する項目を 1 つ選択してください", "이름을 바꿀 항목 하나를 선택하세요" },
    { "新名称：", "New name:", "新しい名前:", "새 이름:" },
    { "重命名失败", "Rename failed", "名前の変更に失敗しました", "이름 바꾸기 실패" },
    { "请先选择要删除的项目", "Select the items to delete first",
      "先に削除する項目を選択してください", "먼저 삭제할 항목을 선택하세요" },
    { "确认删除", "Confirm delete", "削除の確認", "삭제 확인" },
    { "确定要删除%1上的 %2 个项目吗？此操作不可恢复。",
      "Delete %2 items from %1? This action cannot be undone.",
      "%1から %2 個の項目を削除しますか？この操作は元に戻せません。",
      "%1에서 %2개 항목을 삭제하시겠습니까? 이 작업은 되돌릴 수 없습니다." },
    { "服务器", "server", "サーバー", "서버" },
    { "本地", "local", "ローカル", "로컬" },
    { "选择本地文件夹", "Select local folder", "ローカルフォルダーを選択", "로컬 폴더 선택" },
    { "浏览文件夹…", "Browse folder…", "フォルダーを参照…", "폴더 찾아보기…" },
    { "在资源管理器中打开", "Open in File Explorer", "エクスプローラーで開く",
      "파일 탐색기에서 열기" },

    // 主窗口：日志与传输进度
    { "就绪：请点击“连接”登录服务器", "Ready: click \"Connect\" to sign in to the server",
      "準備完了:「接続」をクリックしてサーバーにログインしてください",
      "준비 완료: \"연결\"을 클릭해 서버에 로그인하세요" },
    { "传输日志", "Transfer log", "転送ログ", "전송 로그" },
    { "操作失败：%1", "Operation failed: %1", "操作に失敗しました: %1", "작업 실패: %1" },
    { "错误：%1", "Error: %1", "エラー: %1", "오류: %1" },
    { "取消", "Cancel", "キャンセル", "취소" },
    { "正在取消当前传输…", "Cancelling the current transfer…",
      "現在の転送をキャンセルしています…", "현재 전송을 취소하는 중…" },
    { "正在传输：%1", "Transferring: %1", "転送中: %1", "전송 중: %1" },
    { "%1（共 %2）", "%1 (total %2)", "%1 (合計 %2)", "%1 (총 %2)" },
    { "传输完成", "Transfer complete", "転送が完了しました", "전송 완료" },
    { "传输被中断", "Transfer interrupted", "転送が中断されました", "전송이 중단되었습니다" },

    // 连接对话框
    { "连接到服务器", "Connect to server", "サーバーに接続", "서버에 연결" },
    { "SSH / SFTP 连接", "SSH / SFTP connection", "SSH / SFTP 接続", "SSH / SFTP 연결" },
    { "服务器 IP 或域名，例如 192.168.1.100", "Server IP or domain, e.g. 192.168.1.100",
      "サーバーの IP またはドメイン (例: 192.168.1.100)",
      "서버 IP 또는 도메인 (예: 192.168.1.100)" },
    { "登录用户名，例如 root", "Login user name, e.g. root", "ログインユーザー名 (例: root)",
      "로그인 사용자 이름 (예: root)" },
    { "登录密码", "Login password", "ログインパスワード", "로그인 비밀번호" },
    { "记住密码（仅保存在本机配置文件中）", "Remember password (stored only in the local config file)",
      "パスワードを記憶する (この端末の設定ファイルにのみ保存)",
      "비밀번호 기억 (이 컴퓨터의 설정 파일에만 저장)" },
    { "主机地址", "Host", "ホストアドレス", "호스트 주소" },
    { "端口", "Port", "ポート", "포트" },
    { "用户名", "User name", "ユーザー名", "사용자 이름" },
    { "密码", "Password", "パスワード", "비밀번호" },
    { "提示：连接成功后，把本地文件/文件夹拖到右侧面板即可上传，\n"
      "把远程文件拖到左侧面板即可下载，支持整个目录递归传输。",
      "Tip: after connecting, drag local files/folders to the right panel to upload,\n"
      "and drag remote files to the left panel to download. Whole folders are transferred recursively.",
      "ヒント: 接続後、ローカルのファイル/フォルダーを右側のパネルにドラッグするとアップロードでき、\n"
      "リモートのファイルを左側のパネルにドラッグするとダウンロードできます。フォルダー全体の再帰転送にも対応しています。",
      "팁: 연결 후 로컬 파일/폴더를 오른쪽 패널로 끌어 놓으면 업로드되고,\n"
      "원격 파일을 왼쪽 패널로 끌어 놓으면 다운로드됩니다. 폴더 전체의 재귀 전송을 지원합니다." },
    { "提示", "Notice", "ヒント", "알림" },
    { "请填写服务器地址", "Please enter the server address", "サーバーアドレスを入力してください",
      "서버 주소를 입력하세요" },
    { "请填写登录用户名", "Please enter the login user name", "ログインユーザー名を入力してください",
      "로그인 사용자 이름을 입력하세요" },

    // 文件列表表头
    { "名称", "Name", "名前", "이름" },
    { "大小", "Size", "サイズ", "크기" },
    { "修改时间", "Modified", "更新日時", "수정한 날짜" },
    { "权限", "Permissions", "パーミッション", "권한" },
    { "属性", "Attributes", "属性", "속성" },
};

QString g_language = QStringLiteral("zh");
QHash<QString, const Entry*> g_index;
bool g_indexed = false;

const Entry* find(const QString& zh)
{
    if (!g_indexed) {
        for (const Entry& e : kEntries)
            g_index[QString::fromUtf8(e.zh)] = &e;
        g_indexed = true;
    }
    return g_index.value(zh, nullptr);
}

QString normalize(const QString& code)
{
    const QString c = code.trimmed().toLower();
    if (c.startsWith(QLatin1String("zh")))
        return QStringLiteral("zh");
    if (c.startsWith(QLatin1String("en")))
        return QStringLiteral("en");
    if (c.startsWith(QLatin1String("ja")))
        return QStringLiteral("ja");
    if (c.startsWith(QLatin1String("ko")))
        return QStringLiteral("ko");
    return QString();
}

} // namespace

namespace I18n {

void init()
{
    QString code;

    // 命令行参数优先：--lang en / --lang=ja
    const QStringList args = QCoreApplication::arguments();
    for (int i = 0; i < args.size(); ++i) {
        const QString& a = args.at(i);
        if (a == QLatin1String("--lang") && i + 1 < args.size())
            code = normalize(args.at(i + 1));
        else if (a.startsWith(QLatin1String("--lang=")))
            code = normalize(a.mid(7));
    }

    if (code.isEmpty())
        code = normalize(QSettings().value("ui/language").toString());
    if (code.isEmpty())
        code = normalize(QLocale::system().name());

    g_language = code.isEmpty() ? QStringLiteral("zh") : code;
    QSettings().setValue("ui/language", g_language);
}

QString language()
{
    return g_language;
}

QString nameOf(const QString& code)
{
    if (code == QLatin1String("en"))
        return QStringLiteral("English");
    if (code == QLatin1String("ja"))
        return QStringLiteral("日本語");
    if (code == QLatin1String("ko"))
        return QStringLiteral("한국어");
    return QStringLiteral("简体中文");
}

QStringList available()
{
    return { QStringLiteral("zh"), QStringLiteral("en"), QStringLiteral("ja"), QStringLiteral("ko") };
}

QString t(const char* zh)
{
    const QString key = QString::fromUtf8(zh);
    if (g_language == QLatin1String("zh"))
        return key;

    const Entry* e = find(key);
    if (!e)
        return key;

    if (g_language == QLatin1String("en"))
        return QString::fromUtf8(e->en);
    if (g_language == QLatin1String("ja"))
        return QString::fromUtf8(e->ja);
    if (g_language == QLatin1String("ko"))
        return QString::fromUtf8(e->ko);
    return key;
}

} // namespace I18n