// EnterpriseCounty Native Windows Application Installer (MSVC Win32 GUI/CLI)
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "advapi32.lib")

namespace
{
	std::wstring GetExeDirectory()
	{
		wchar_t buf[MAX_PATH]{};
		GetModuleFileNameW(nullptr, buf, MAX_PATH);
		std::wstring path(buf);
		size_t pos = path.find_last_of(L"\\/");
		return (pos != std::wstring::npos) ? path.substr(0, pos) : L".";
	}

	bool DirExists(const std::wstring& path)
	{
		DWORD attr = GetFileAttributesW(path.c_str());
		return (attr != INVALID_FILE_ATTRIBUTES) && (attr & FILE_ATTRIBUTE_DIRECTORY);
	}

	void EnsureDirRecursive(const std::wstring& dir)
	{
		if (dir.empty() || DirExists(dir)) return;
		size_t pos = dir.find_last_of(L"\\/");
		if (pos != std::wstring::npos && pos > 2)
		{
			EnsureDirRecursive(dir.substr(0, pos));
		}
		CreateDirectoryW(dir.c_str(), nullptr);
	}

	bool CopyDirRecursive(const std::wstring& src, const std::wstring& dst)
	{
		EnsureDirRecursive(dst);
		WIN32_FIND_DATAW fd{};
		std::wstring pattern = src + L"\\*";
		HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
		if (h == INVALID_HANDLE_VALUE) return false;

		bool ok = true;
		do
		{
			std::wstring name = fd.cFileName;
			if (name == L"." || name == L"..") continue;
			std::wstring sPath = src + L"\\" + name;
			std::wstring dPath = dst + L"\\" + name;
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				if (!CopyDirRecursive(sPath, dPath)) ok = false;
			}
			else
			{
				if (!CopyFileW(sPath.c_str(), dPath.c_str(), FALSE)) ok = false;
			}
		} while (FindNextFileW(h, &fd));
		FindClose(h);
		return ok;
	}

	void CreateShortcut(const std::wstring& lnkPath, const std::wstring& targetExe, const std::wstring& args, const std::wstring& workDir, const std::wstring& desc, const std::wstring& iconPath)
	{
		IShellLinkW* psl = nullptr;
		if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (LPVOID*)&psl)))
		{
			psl->SetPath(targetExe.c_str());
			psl->SetArguments(args.c_str());
			psl->SetWorkingDirectory(workDir.c_str());
			psl->SetDescription(desc.c_str());
			if (!iconPath.empty())
			{
				psl->SetIconLocation(iconPath.c_str(), 0);
			}
			IPersistFile* ppf = nullptr;
			if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (LPVOID*)&ppf)))
			{
				ppf->Save(lnkPath.c_str(), TRUE);
				ppf->Release();
			}
			psl->Release();
		}
	}

	bool PickInstallFolderDialog(std::wstring& inOutFolder)
	{
		IFileOpenDialog* pfd = nullptr;
		if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd))) || !pfd)
		{
			return false;
		}
		DWORD opts = 0;
		pfd->GetOptions(&opts);
		pfd->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
		pfd->SetTitle(L"Choose Enterprise County Install Folder");
		pfd->SetOkButtonLabel(L"Install Here");

		IShellItem* psiInit = nullptr;
		if (SUCCEEDED(SHCreateItemFromParsingName(inOutFolder.c_str(), nullptr, IID_PPV_ARGS(&psiInit))) && psiInit)
		{
			pfd->SetFolder(psiInit);
			psiInit->Release();
		}

		bool picked = false;
		if (SUCCEEDED(pfd->Show(nullptr)))
		{
			IShellItem* psiResult = nullptr;
			if (SUCCEEDED(pfd->GetResult(&psiResult)) && psiResult)
			{
				PWSTR pszPath = nullptr;
				if (SUCCEEDED(psiResult->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath)
				{
					std::wstring chosen(pszPath);
					std::wstring lower = chosen;
					std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);
					if (lower.size() < 16 || lower.rfind(L"enterprisecounty") != lower.size() - 16)
					{
						if (!chosen.empty() && chosen.back() != L'\\' && chosen.back() != L'/')
						{
							chosen += L"\\";
						}
						chosen += L"EnterpriseCounty";
					}
					inOutFolder = chosen;
					picked = true;
					CoTaskMemFree(pszPath);
				}
				psiResult->Release();
			}
		}
		pfd->Release();
		return picked;
	}

	std::wstring ParseDirArg(const std::wstring& cmd)
	{
		size_t pos = cmd.find(L"/DIR=");
		if (pos == std::wstring::npos) pos = cmd.find(L"/dir=");
		if (pos == std::wstring::npos) return L"";
		pos += 5;
		if (pos >= cmd.size()) return L"";
		if (cmd[pos] == L'"')
		{
			size_t endQ = cmd.find(L'"', pos + 1);
			return (endQ != std::wstring::npos) ? cmd.substr(pos + 1, endQ - pos - 1) : cmd.substr(pos + 1);
		}
		size_t endS = cmd.find(L' ', pos);
		return (endS != std::wstring::npos) ? cmd.substr(pos, endS - pos) : cmd.substr(pos);
	}
	bool TryExtractEmbeddedPayload(const std::wstring& selfExePath, const std::wstring& outDir, const bool bSilent)
	{
		HANDLE hExe = CreateFileW(selfExePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (hExe == INVALID_HANDLE_VALUE) return false;

		LARGE_INTEGER liSize{};
		if (!GetFileSizeEx(hExe, &liSize) || liSize.QuadPart <= 16)
		{
			CloseHandle(hExe);
			return false;
		}
		LARGE_INTEGER footerPos{};
		footerPos.QuadPart = liSize.QuadPart - 16;
		SetFilePointerEx(hExe, footerPos, nullptr, FILE_BEGIN);
		unsigned long long zipSize = 0;
		char magic[8]{};
		DWORD readBytes = 0;
		BOOL ok = ReadFile(hExe, &zipSize, 8, &readBytes, nullptr) && readBytes == 8
			&& ReadFile(hExe, magic, 8, &readBytes, nullptr) && readBytes == 8;
		if (!ok || memcmp(magic, "ECPAYLD1", 8) != 0 || zipSize == 0 || zipSize >= static_cast<unsigned long long>(liSize.QuadPart - 16))
		{
			CloseHandle(hExe);
			return false;
		}

		EnsureDirRecursive(outDir);
		std::wstring zipPath = outDir + L"\\ec_embedded_payload.zip";
		HANDLE hZip = CreateFileW(zipPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (hZip == INVALID_HANDLE_VALUE)
		{
			CloseHandle(hExe);
			return false;
		}

		LARGE_INTEGER dataPos{};
		dataPos.QuadPart = liSize.QuadPart - 16 - static_cast<LONGLONG>(zipSize);
		SetFilePointerEx(hExe, dataPos, nullptr, FILE_BEGIN);

		std::vector<char> buf(1024 * 1024);
		unsigned long long remaining = zipSize;
		bool writeOk = true;
		while (remaining > 0)
		{
			DWORD toRead = static_cast<DWORD>((remaining < buf.size()) ? remaining : buf.size());
			DWORD got = 0;
			if (!ReadFile(hExe, buf.data(), toRead, &got, nullptr) || got == 0) { writeOk = false; break; }
			DWORD written = 0;
			if (!WriteFile(hZip, buf.data(), got, &written, nullptr) || written != got) { writeOk = false; break; }
			remaining -= got;
		}
		CloseHandle(hZip);
		CloseHandle(hExe);
		if (!writeOk)
		{
			DeleteFileW(zipPath.c_str());
			return false;
		}

		std::wstring tarArgs = L"-xf \"" + zipPath + L"\" -C \"" + outDir + L"\"";
		SHELLEXECUTEINFOW sei{};
		sei.cbSize = sizeof(sei);
		sei.fMask = SEE_MASK_NOCLOSEPROCESS;
		sei.lpVerb = L"open";
		sei.lpFile = L"tar.exe";
		sei.lpParameters = tarArgs.c_str();
		sei.nShow = bSilent ? SW_HIDE : SW_SHOWNORMAL;
		if (ShellExecuteExW(&sei) && sei.hProcess)
		{
			WaitForSingleObject(sei.hProcess, INFINITE);
			CloseHandle(sei.hProcess);
		}
		DeleteFileW(zipPath.c_str());
		return DirExists(outDir + L"\\Windows") || DirExists(outDir + L"\\EnterpriseCounty");
	}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR lpCmdLine, int)
{
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	std::wstring cmd(lpCmdLine ? lpCmdLine : L"");
	bool bSilent = (cmd.find(L"/S") != std::wstring::npos || cmd.find(L"/s") != std::wstring::npos);

	wchar_t selfBuf[MAX_PATH]{};
	GetModuleFileNameW(nullptr, selfBuf, MAX_PATH);
	std::wstring selfExePath(selfBuf);

	std::wstring setupDir = GetExeDirectory();
	std::wstring payloadSrc = setupDir + L"\\Windows";
	if (!DirExists(payloadSrc))
	{
		payloadSrc = setupDir + L"\\payload\\Windows";
	}
	if (!DirExists(payloadSrc))
	{
		payloadSrc = setupDir + L"\\Installers\\payload\\Windows";
	}
	if (!DirExists(payloadSrc))
	{
		payloadSrc = setupDir + L"\\..\\payload\\Windows";
	}

	wchar_t tempPath[MAX_PATH]{};
	GetTempPathW(MAX_PATH, tempPath);
	std::wstring sfxOutRoot = std::wstring(tempPath) + L"EnterpriseCountySetup";

	if (!DirExists(payloadSrc) && TryExtractEmbeddedPayload(selfExePath, sfxOutRoot, bSilent))
	{
		payloadSrc = DirExists(sfxOutRoot + L"\\Windows") ? (sfxOutRoot + L"\\Windows") : sfxOutRoot;
	}

	if (!DirExists(payloadSrc))
	{
		if (!bSilent)
		{
			if (MessageBoxW(nullptr,
				L"Local game payload folder was not found beside installer.exe.\n\n"
				L"Download the standalone Enterprise County Release installer (~910 MB) from GitHub Releases and install automatically?",
				L"Enterprise County Web Installer", MB_ICONQUESTION | MB_YESNO) != IDYES)
			{
				CoUninitialize();
				return 2;
			}
		}

		EnsureDirRecursive(sfxOutRoot);
		std::wstring dlExePath = sfxOutRoot + L"\\installer_release.exe";
		std::wstring psCmd =
			L"-NoProfile -ExecutionPolicy Bypass -Command \""
			L"$ErrorActionPreference='Stop'; "
			L"$url='https://github.com/mflynn840/Dealership-simulator/releases/latest/download/installer.exe'; "
			L"$dst='" + dlExePath + L"'; "
			L"Write-Host 'Downloading Enterprise County installer.exe from GitHub Releases...'; "
			L"& curl.exe -fL --progress-bar $url -o $dst\"";

		SHELLEXECUTEINFOW sei{};
		sei.cbSize = sizeof(sei);
		sei.fMask = SEE_MASK_NOCLOSEPROCESS;
		sei.lpVerb = L"open";
		sei.lpFile = L"powershell.exe";
		sei.lpParameters = psCmd.c_str();
		sei.nShow = bSilent ? SW_HIDE : SW_SHOWNORMAL;
		if (ShellExecuteExW(&sei) && sei.hProcess)
		{
			WaitForSingleObject(sei.hProcess, INFINITE);
			CloseHandle(sei.hProcess);
		}
		DWORD dlAttr = GetFileAttributesW(dlExePath.c_str());
		if (dlAttr != INVALID_FILE_ATTRIBUTES && !(dlAttr & FILE_ATTRIBUTE_DIRECTORY))
		{
			SHELLEXECUTEINFOW runSei{};
			runSei.cbSize = sizeof(runSei);
			runSei.fMask = SEE_MASK_NOCLOSEPROCESS;
			runSei.lpVerb = L"open";
			runSei.lpFile = dlExePath.c_str();
			runSei.lpParameters = bSilent ? L"/S" : L"";
			runSei.nShow = SW_SHOWNORMAL;
			DWORD ec = 0;
			if (ShellExecuteExW(&runSei) && runSei.hProcess)
			{
				WaitForSingleObject(runSei.hProcess, INFINITE);
				GetExitCodeProcess(runSei.hProcess, &ec);
				CloseHandle(runSei.hProcess);
			}
			CoUninitialize();
			return static_cast<int>(ec);
		}
		if (!bSilent)
		{
			MessageBoxW(nullptr,
				L"Could not download installer.exe from GitHub Releases.\n"
				L"Download installer.exe manually from github.com/mflynn840/Dealership-simulator/releases/latest.",
				L"Enterprise County Installer", MB_ICONERROR | MB_OK);
		}
		CoUninitialize();
		return 2;
	}

	wchar_t localApp[MAX_PATH]{};
	SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localApp);
	std::wstring installRoot = ParseDirArg(cmd);
	if (installRoot.empty())
	{
		installRoot = std::wstring(localApp) + L"\\Programs\\EnterpriseCounty";
	}

	if (!bSilent)
	{
		while (true)
		{
			std::wstring prompt =
				L"Ready to install Enterprise County?\n\n"
				L"Install Location:\n" + installRoot + L"\n\n"
				L"YES = Install Here & Add Desktop Icon\n"
				L"NO = Change Install Folder\n"
				L"CANCEL = Exit Setup";
			int choice = MessageBoxW(nullptr, prompt.c_str(), L"Enterprise County Setup", MB_ICONQUESTION | MB_YESNOCANCEL);
			if (choice == IDYES)
			{
				break;
			}
			if (choice == IDNO)
			{
				std::wstring browseStart = installRoot;
				size_t slash = browseStart.find_last_of(L"\\/");
				if (slash != std::wstring::npos) browseStart = browseStart.substr(0, slash);
				std::wstring picked = browseStart;
				if (PickInstallFolderDialog(picked))
				{
					installRoot = picked;
				}
				continue;
			}
			CoUninitialize();
			return 0;
		}
	}

	if (!CopyDirRecursive(payloadSrc, installRoot))
	{
		if (!bSilent)
		{
			MessageBoxW(nullptr, L"Failed copying application files to install directory.", L"Enterprise County Setup", MB_ICONERROR);
		}
		CoUninitialize();
		return 3;
	}

	std::wstring targetExe = installRoot + L"\\EnterpriseCounty.exe";
	std::wstring icoFile = installRoot + L"\\EnterpriseCounty.ico";
	DWORD icoAttr = GetFileAttributesW(icoFile.c_str());
	std::wstring iconTarget = (icoAttr != INVALID_FILE_ATTRIBUTES && !(icoAttr & FILE_ATTRIBUTE_DIRECTORY))
		? icoFile
		: targetExe;
	std::wstring args = L"-WINDOWED -ResX=1600 -ResY=900";

	// Desktop Icon & Start Menu Shortcuts
	wchar_t desktopDir[MAX_PATH]{};
	if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desktopDir)))
	{
		CreateShortcut(std::wstring(desktopDir) + L"\\Enterprise County.lnk", targetExe, args, installRoot, L"Launch Enterprise County", iconTarget);
	}
	wchar_t startMenuDir[MAX_PATH]{};
	if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROGRAMS, nullptr, 0, startMenuDir)))
	{
		std::wstring ecMenu = std::wstring(startMenuDir) + L"\\Enterprise County";
		EnsureDirRecursive(ecMenu);
		CreateShortcut(ecMenu + L"\\Enterprise County.lnk", targetExe, args, installRoot, L"Launch Enterprise County", iconTarget);
	}

	// Best-effort Firewall rule for LAN Multiplayer UDP 7777
	ShellExecuteW(nullptr, L"open", L"netsh.exe",
		L"advfirewall firewall add rule name=\"EnterpriseCounty_LAN\" dir=in action=allow protocol=UDP localport=7777",
		nullptr, SW_HIDE);

	if (!bSilent)
	{
		if (MessageBoxW(nullptr,
			L"Enterprise County installed cleanly!\n\nLaunch the game now?",
			L"Installation Complete", MB_ICONINFORMATION | MB_YESNO) == IDYES)
		{
			ShellExecuteW(nullptr, L"open", targetExe.c_str(), args.c_str(), installRoot.c_str(), SW_SHOWNORMAL);
		}
	}
	CoUninitialize();
	return 0;
}
