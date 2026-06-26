; --- 1. 预处理器定义 (方便统一管理版本和信息) ---
#define MyAppName "TabType"
#define MyAppVersion "0.0.1"
#define MyAppPublisher "CloudSwordSage"
#define MyAppExeName "TabType.exe"
#define MyAppId "{{b17b703c-37df-49dc-a083-670f1f582502}}"

[Setup]
; 应用基本信息
AppId={#MyAppId}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}

; 【关键】：64位专属配置，确保安装到 C:\Program Files 而不是 (x86)
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

; 默认安装路径 (使用 commonpf64 变量)
DefaultDirName={commonpf64}\{#MyAppName}
DefaultGroupName={#MyAppName}

; 【关键】：要求管理员权限，安装时会弹出 UAC 提示
PrivilegesRequired=admin

; 许可协议 (读取项目根目录的 LICENSE 文件)
LicenseFile=LICENSE

; 输出配置：安装包生成在项目根目录
OutputDir=./
OutputBaseFilename=TabType_Setup_v{#MyAppVersion}

; 压缩与界面配置
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes

; 图标 (可选，如果有自定义图标可以取消注释)
SetupIconFile=resources\app.ico

[Languages]
; 使用简体中文语言包 (Inno Setup 安装目录下自带)
Name: "chinesesimplified"; MessagesFile: "compiler:Languages\ChineseSimplified.isl"

; --- 2. 任务 (Tasks)：用于实现“开机自启动”的可选勾选 ---
[Tasks]
; 定义一个名为 autostart 的任务，默认不勾选 (Flags: unchecked)
Name: "autostart"; Description: "开机时自动启动 {#MyAppName}"; GroupDescription: "附加选项:"; Flags: unchecked

; --- 3. 文件复制：从 dist 目录收集所有产物 ---
[Files]
; 将 dist 目录下的所有文件及子目录递归复制到安装目录
; ignoreversion 确保覆盖旧文件
Source: "dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

; --- 4. 快捷方式创建 ---
[Icons]
; 开始菜单快捷方式
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\卸载 {#MyAppName}"; Filename: "{uninstallexe}"
; 桌面快捷方式
Name: "{commondesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"

; --- 5. 注册表操作：根据是否勾选 autostart 任务，写入开机自启项 ---
[Registry]
; 只有当用户勾选了 autostart 任务时，才写入这条注册表
Root: HKLM; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#MyAppName}"; ValueData: """{app}\{#MyAppExeName}"""; Tasks: autostart

; --- 6. 安装完成后的操作 ---
[Run]
; 安装完成后，提供“立即运行”的复选框
Filename: "{app}\{#MyAppExeName}"; Description: "立即运行 {#MyAppName}"; Flags: nowait postinstall skipifsilent

; --- 7. 卸载配置 ---
[UninstallDelete]
; 清理可能产生的临时文件 (如果有)

[Code]
// 卸载前提示关闭程序 (可选的 Pascal 脚本)
function InitializeUninstall(): Boolean;
begin
  Result := True;
  if MsgBox('卸载前请确保 {#MyAppName} 已完全退出（包括系统托盘）。' + #13#10 + '是否继续卸载？', mbConfirmation, MB_YESNO) = idNo then
    Result := False;
end;
