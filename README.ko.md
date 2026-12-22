[简体中文](README.md) | [English](README.en.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

# FileBridge(파일 브리지)

[![Release](https://img.shields.io/github/v/release/liulei9898/filebridge?label=release&color=2f6feb&logo=github)](https://github.com/liulei9898/filebridge/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/liulei9898/filebridge/total?color=2f6feb)](https://github.com/liulei9898/filebridge/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-0f7b4f)](https://github.com/liulei9898/filebridge/releases)
[![License](https://img.shields.io/badge/license-MIT-2f6feb)](LICENSE)

Windows 데스크톱용 SFTP 파일 전송 도구로, 로컬과 원격 서버(Linux, Windows Server 등) 사이에서 드래그 앤 드롭 방식으로 파일을 업로드, 다운로드, 관리합니다. 클라이언트는 Windows 10/11 x64에서 실행되며, 서버 측은 표준 SSH/SFTP 서비스만 제공하면 됩니다. **Linux(Ubuntu/CentOS/Debian)와 Windows Server(OpenSSH) 모두 실측 검증을 마쳤습니다**. **C++ / Qt 5**로 작성되었고 전송 계층은 **libssh2**를 사용합니다. 단일 파일 그린 배포 방식이며 Python 등 별도 런타임이 필요하지 않습니다.

[![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?logo=cplusplus&logoColor=white)](#)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52?logo=qt&logoColor=white)](#)
[![libssh2](https://img.shields.io/badge/libssh2-SFTP-6b7c93)](#)

## 기능

- **2분할 화면**: 왼쪽은 로컬 디렉터리, 오른쪽은 원격 디렉터리이며 경로 표시줄에 직접 입력하여 이동할 수 있습니다
- **다국어 UI**: 중국어 간체 / English / 日本語 / 한국어. 도구 모음의 언어 버튼으로 전환하면 자동 재시작 후 적용되며, `--lang en` 시작 인수를 사용하거나 시스템 언어를 따를 수도 있습니다
- **드래그 앤 드롭 전송**: 로컬 파일/폴더를 오른쪽 창으로 끌어다 놓으면 업로드(폴더는 자동으로 재귀 생성), 원격 파일을 왼쪽 창으로 끌어다 놓으면 다운로드합니다. Windows 파일 탐색기에서 직접 끌어다 놓을 수도 있습니다
- **서버 파일 관리**: 새 파일, 새 폴더, 이름 바꾸기, 잘라내기/붙여넣기로 이동, 재귀 삭제, 새로 고침, 상위 디렉터리
- **대용량 파일 진행률**: 256 KB 단위로 실시간 갱신하며 현재 파일, 전송량/전체량, 백분율을 표시하고 도중에 취소할 수 있습니다
- **이어받기 전송**: '파일 크기 + 수정 시간'으로 판단하여 중단된 지점부터 자동으로 이어서 전송하고, 완료된 파일은 자동으로 건너뜁니다
- **강제 덮어쓰기**: `Shift`를 누른 채 업로드/다운로드하면 이어받기와 건너뛰기 판단을 무시하고 항상 처음부터 덮어씁니다
- **단일 인스턴스 실행**: 다시 실행해도 두 번째 창이 열리지 않고 기존 창을 활성화합니다
- **트레이로 최소화**: 최소화하면 트레이에 상주하며 아이콘을 더블클릭하면 복원되고, 트레이 메뉴에서 종료할 수 있습니다
- **호스트 지문 검증**: 첫 연결 시 서버 지문을 기록하고 이후 지문이 바뀌면 경고합니다(중간자 공격 방지)

## 지원하는 서버

클라이언트는 표준 SSH/SFTP에만 의존하며 특정 운영 체제에 종속되지 않습니다. 서버 측은 다음 중 하나를 선택하십시오:

| 서버 운영 체제 | 설명 |
|---|---|
| Linux(Ubuntu / CentOS / Debian / Alma 등) | OpenSSH에 SFTP 하위 시스템이 포함되어 있어 별도 설정 없이 사용할 수 있습니다 |
| Windows Server 2019 / 2022, Windows 10 / 11 | 내장된 'OpenSSH 서버' 선택적 기능을 활성화하면 됩니다(PowerShell: `Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0`). 이어서 `Start-Service sshd`를 실행합니다 |
| 타사 SFTP 서버 | Bitvise, Cerberus, FreeSSHd 등 표준 구현도 동일하게 사용할 수 있습니다 |

Windows 서버에서는 다음과 같은 차이가 있습니다:

- 원격 경로는 드라이브 문자 형식 `/C:/Users/<사용자 이름>`을 사용하며, 연결 후 해당 계정의 홈 디렉터리로 자동 이동합니다
- 권한 열에는 OpenSSH가 에뮬레이션한 Unix 권한 비트가 표시되며 Windows ACL을 의미하지 않습니다
- 사용자 디렉터리 내 호환성 디렉터리(`Application Data`, `Cookies`, `Local Settings`, `My Documents` 등)는 시스템 junction이며 OpenSSH의 지원이 완전하지 않아 일부 디렉터리에 들어가지 못할 수 있습니다

## 작업 및 단축키

| 작업 | 진입점 |
|---|---|
| 연결 / 연결 끊기 | 도구 모음의 '연결', '연결 끊기', `Ctrl+N`으로 연결 대화상자 열기 |
| 업로드 / 다운로드 | 도구 모음 버튼, 드래그 앤 드롭, 원격 파일 더블클릭으로 다운로드 |
| 로컬 디렉터리 탐색 | 로컬 창 경로 상자 오른쪽의 탐색 버튼, `Ctrl+B` |
| 새 폴더 / 새 파일 | 도구 모음 / 상황에 맞는 메뉴 |
| 이름 바꾸기 / 삭제 | 도구 모음 / 상황에 맞는 메뉴(삭제는 다중 선택과 폴더 재귀 삭제 지원) |
| 이동 | 상황에 맞는 메뉴 '잘라내기' → 대상 디렉터리에서 '현재 디렉터리에 붙여넣기'. 또는 목록의 폴더 행으로 드래그 |
| 새로 고침 / 상위 디렉터리 | 도구 모음, `F5`로 새로 고침 |
| 강제 덮어쓰기 | `Shift` + '업로드/다운로드' 클릭, 또는 드래그할 때 `Shift` 누르기 |

## 전송 규칙

| 대상과 원본의 관계 | 동작 |
|---|---|
| 대상이 없음 | 처음부터 전송 |
| 대상이 더 작음(중단 잔여물) | 이어받기 전송 |
| 크기가 같고 대상 시간이 원본보다 이르지 않음(허용 오차 2초) | 건너뛰고 전송하지 않음 |
| 크기가 같지만 대상 시간이 더 이름 | 만료된 파일로 간주하여 처음부터 덮어쓰기 |
| 대상이 더 큼 | 처음부터 덮어쓰기 |
| 전송 취소 또는 네트워크 끊김 | 전송된 부분을 보존하고 다음에 이어서 전송 가능 |

## 빌드

### 종속성

- Visual Studio 2022(MSVC x64) 및 CMake ≥ 3.20
- Qt 5.12+(Widgets, Network 모듈)
- libssh2 정적 라이브러리(WinCNG 백엔드, 타사 DLL 종속성 없음)

### 컴파일

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=<Qt5 설치 경로> ^
      -DLIBSSH2_ROOT=<libssh2 설치 경로>
cmake --build build --config Release
```

결과물은 `build/Release/FileBridge.exe`입니다.

### 패키징 및 배포

exe를 배포 디렉터리에 복사한 뒤 Qt에 포함된 도구로 런타임 라이브러리를 채웁니다:

```bash
windeployqt --release --no-translations --no-opengl-sw <배포 폴더>/FileBridge.exe
```

배포 디렉터리를 통째로 배포하면 바로 실행됩니다(Qt 런타임 라이브러리 포함).

> 주의: `windeployqt`는 Qt 자체의 외부 의존성을 복사하지 않습니다. Qt를 conda나 MSYS2에서 설치했다면 `Qt5Network`에는 `libssl-3-x64.dll`과 `libcrypto-3-x64.dll`도 필요합니다. 또한 `FileBridge.exe`는 MSVC 런타임 `MSVCP140.dll`, `MSVCP140_1.dll`, `MSVCP140_2.dll`, `VCRUNTIME140.dll`, `VCRUNTIME140_1.dll`에 의존합니다. 하나라도 없으면 다른 PC에서 "xxx.dll을(를) 찾을 수 없습니다" 오류로 실행되지 않습니다. 이 파일들은 모두 배포 패키지에 들어 있으니 exe만이 아니라 **폴더 전체**를 복사하세요.

## 설정 및 보안

- 연결 매개변수, 호스트 지문, 마지막으로 사용한 로컬 디렉터리는 레지스트리 `HKCU\Software\FileBridge\FileBridge`에 저장됩니다
- '비밀번호 기억'은 **로컬에 평문으로 저장**되므로 개인 PC에서만 사용하고, 공용 장비에서는 선택하지 마십시오
- 첫 연결 시 서버 호스트 공개 키 지문을 기록하고, 지문이 바뀌면 대화상자로 알립니다
- 이 프로그램은 어떤 데이터도 수집하거나 업로드하지 않습니다

## 디렉터리 구조

```
├─ CMakeLists.txt        # 빌드 스크립트(Qt5 + libssh2)
├─ res/                  # 아이콘, 리소스 매니페스트, Windows 버전 정보
│  ├─ app.ico            # 다중 크기 애플리케이션 아이콘
│  ├─ app.rc             # 아이콘 + VERSIONINFO
│  ├─ icons/             # UI 라인 아이콘(SVG)
│  └─ resources.qrc
└─ src/
   ├─ main.cpp           # 진입점: 스타일, 단일 인스턴스 제어
   ├─ mainwindow.*       # 메인 창: 2분할, 도구 모음, 드래그 앤 드롭, 트레이, 전송 진행률
   ├─ fileview.*         # 드래그 앤 드롭을 지원하는 파일 목록 뷰
   ├─ connectdialog.*    # 연결 대화상자
   ├─ sftpsession.*      # SFTP 프로토콜 계층: 디렉터리 목록, 업로드/다운로드, 이어받기, 파일 작업
   ├─ sshworker.*        # 작업자 스레드: 작업 큐, 취소, 진행률 콜백
   └─ entrytablemodel.*  # 파일 목록 데이터 모델
```

## 알려진 제한 사항

- 이어받기는 파일 크기와 수정 시간을 기준으로 하며 내용 해시 검증은 하지 않습니다
- 이어받기 전송은 서버가 `sftp_seek64`를 지원해야 합니다(OpenSSH는 모두 지원)
- 비밀번호 인증 SFTP만 지원하며 키 로그인과 프록시는 아직 지원하지 않습니다
- Windows 데스크톱만 대상으로 하며 다른 플랫폼은 지원하지 않습니다

## 라이선스

[MIT](LICENSE)