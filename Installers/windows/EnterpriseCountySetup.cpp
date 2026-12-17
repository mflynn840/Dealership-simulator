// EnterpriseCounty Native Windows Application Installer (MSVC Win32 GUI/CLI)
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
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

	void CreateShortcut(const std::wstring& lnkPath, const std::wstring& targetExe, const std::wstring& args, const std::wstring& workDir, const std::wstring& desc)
	{
		IShellLinkW* psl = nullptr;
		if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (LPVOID*)&psl)))
		{
			psl->SetPath(targetExe.c_str());
			psl->SetArguments(args.c_str());
			psl->SetWorkingDirectory(workDir.c_str());
			psl->SetDescription(desc.c_str());
			IPersistFile* ppf = nullptr;
			if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (LPVOID*)&ppf)))
			{
				ppf->Save(lnkPath.c_str(), TRUE);
				ppf->Release();
			}
			psl->Release();
		}
	}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR lpCmdLine, int)
{
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	std::wstring cmd(lpCmdLine ? lpCmdLine : L"");
	bool bSilent = (cmd.find(L"/S") != std::wstring::npos || cmd.find(L"/s") != std::wstring::npos);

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
	if (!DirExists(payloadSrc))
	{
		if (!bSilent)
		{
			if (MessageBoxW(nullptr,
				L"Local game payload folder 'Windows' was not found beside installer.exe.\n\n"
				L"Download the latest playable build (~1.1 GB) directly from GitHub Releases and install automatically?",
				L"Enterprise County Web Installer", MB_ICONQUESTION | MB_YESNO) != IDYES)
			{
				CoUninitialize();
				return 2;
			}
		}

		wchar_t tempPath[MAX_PATH]{};
		GetTempPathW(MAX_PATH, tempPath);
		std::wstring dlRoot = std::wstring(tempPath) + L"EnterpriseCountySetup";
		std::wstring zipPath = dlRoot + L"\\EnterpriseCounty-Win64.zip";
		EnsureDirRecursive(dlRoot);

		std::wstring psCmd =
			L"-NoProfile -ExecutionPolicy Bypass -Command \""
			L"$ErrorActionPreference='Stop'; "
			L"$url='https://github.com/mflynn840/Dealership-simulator/releases/latest/download/EnterpriseCounty-Win64.zip'; "
			L"$zip='" + zipPath + L"'; "
			L"$out='" + dlRoot + L"'; "
			L"Write-Host 'Downloading Enterprise County latest build from GitHub Releases...'; "
			L"& curl.exe -fL --progress-bar $url -o $zip; "
			L"Write-Host 'Extracting package...'; "
			L"& tar.exe -xf $zip -C $out\"";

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
		if (DirExists(dlRoot + L"\\Windows"))
		{
			payloadSrc = dlRoot + L"\\Windows";
		}
		else if (DirExists(dlRoot + L"\\EnterpriseCounty"))
		{
			payloadSrc = dlRoot;
		}
		else
		{
			if (!bSilent)
			{
				MessageBoxW(nullptr,
					L"Could not download or extract the GitHub Release build.\n"
					L"Please download EnterpriseCounty-Win64.zip from github.com/mflynn840/Dealership-simulator/releases/latest.",
					L"Enterprise County Installer", MB_ICONERROR | MB_OK);
			}
			CoUninitialize();
			return 2;
		}
	}

	wchar_t localApp[MAX_PATH]{};
	SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localApp);
	std::wstring installRoot = std::wstring(localApp) + L"\\Programs\\EnterpriseCounty";

	if (!bSilent)
	{
		std::wstring prompt =
			L"Install Enterprise County as a standalone desktop application?\n\n"
			L"Install Location:\n" + installRoot + L"\n\n"
			L"Includes Desktop & Start Menu shortcuts + LAN UDP Port 7777 rule.";
		if (MessageBoxW(nullptr, prompt.c_str(), L"Enterprise County Setup", MB_ICONQUESTION | MB_YESNO) != IDYES)
		{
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
	std::wstring args = L"-WINDOWED -ResX=1600 -ResY=900";

	// Desktop & Start Menu Shortcuts
	wchar_t desktopDir[MAX_PATH]{};
	if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desktopDir)))
	{
		CreateShortcut(std::wstring(desktopDir) + L"\\Enterprise County.lnk", targetExe, args, installRoot, L"Launch Enterprise County");
	}
	wchar_t startMenuDir[MAX_PATH]{};
	if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROGRAMS, nullptr, 0, startMenuDir)))
	{
		std::wstring ecMenu = std::wstring(startMenuDir) + L"\\Enterprise County";
		EnsureDirRecursive(ecMenu);
		CreateShortcut(ecMenu + L"\\Enterprise County.lnk", targetExe, args, installRoot, L"Launch Enterprise County");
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
