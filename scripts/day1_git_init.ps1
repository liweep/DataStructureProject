<#
.SYNOPSIS
    Day 1 Git 分支初始化脚本。

.DESCRIPTION
    在项目根目录创建 main、develop 与六名成员的个人开发分支。
    脚本可重复执行：已存在的分支会跳过，不会删除任何分支。
    若仓库还没有提交，会创建一个空初始提交，便于创建分支；
    不会自动 add 或提交你的业务文件，避免误提交大数据集。

.PARAMETER RemoteUrl
    远程仓库地址，例如 git@github.com:team/DataStructureProject.git。
    为空时只创建本地分支，不推送。

.PARAMETER SkipPush
    只创建本地分支，不执行 git push。

.EXAMPLE
    .\day1_git_init.ps1 -RemoteUrl "git@github.com:team/DataStructureProject.git"

.EXAMPLE
    .\day1_git_init.ps1 -SkipPush
#>
[CmdletBinding()]
param(
    [string]$RemoteUrl = "",
    [switch]$SkipPush
)

$ErrorActionPreference = "Stop"

function Invoke-Git {
    param([string[]]$GitArgs)
    & git @GitArgs
    if ($LASTEXITCODE -ne 0) {
        throw "git $($GitArgs -join ' ') 失败，退出码 $LASTEXITCODE"
    }
}

function Test-GitBranch {
    param([string]$Name)
    $oldPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & git show-ref --verify --quiet "refs/heads/$Name" > $null 2>&1
    $exists = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $oldPreference
    return $exists
}

function Test-GitHead {
    $oldPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & git rev-parse --verify --quiet HEAD > $null 2>&1
    $exists = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $oldPreference
    return $exists
}

function Test-GitRemoteBranch {
    param([string]$Name)
    $oldPreference = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    & git show-ref --verify --quiet "refs/remotes/origin/$Name" > $null 2>&1
    $exists = ($LASTEXITCODE -eq 0)
    $ErrorActionPreference = $oldPreference
    return $exists
}

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "未找到 git，请先安装 Git 并加入 PATH。"
}

$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location $projectRoot
Write-Host "项目根目录：$projectRoot"

if (-not (Test-Path ".git")) {
    Invoke-Git @("init")
    Write-Host "已初始化 Git 仓库"
}

# 确保 main 存在，并且至少有一个提交
$hasCommit = Test-GitHead

if (-not $hasCommit) {
    if (-not (Test-GitBranch "main")) {
        Invoke-Git @("checkout", "-b", "main")
    }
    Invoke-Git @("commit", "--allow-empty", "-m", "chore(repo): 初始化仓库")
    Write-Host "已创建空初始提交（未自动提交业务文件）"
} else {
    if (-not (Test-GitBranch "main")) {
        Invoke-Git @("branch", "main")
        Write-Host "已创建 main 分支"
    }
    Invoke-Git @("checkout", "main")
}

# 配置 origin：命令行传入优先；否则沿用已有 origin
$remotes = @(& git remote)
$hasOrigin = $remotes -contains "origin"

if ($RemoteUrl -ne "") {
    if ($hasOrigin) {
        Invoke-Git @("remote", "set-url", "origin", $RemoteUrl)
    } else {
        Invoke-Git @("remote", "add", "origin", $RemoteUrl)
    }
    $hasOrigin = $true
    Write-Host "origin 已配置：$RemoteUrl"
}

if ($hasOrigin) {
    Invoke-Git @("fetch", "origin", "--prune")
    Write-Host "已拉取 origin 分支信息"
}

# 创建 develop：远程已有则跟踪远程，否则从 main 创建
if (-not (Test-GitBranch "develop")) {
    if ($hasOrigin -and (Test-GitRemoteBranch "develop")) {
        Invoke-Git @("checkout", "-b", "develop", "--track", "origin/develop")
        Write-Host "已从 origin/develop 创建本地 develop"
    } else {
        Invoke-Git @("checkout", "-b", "develop", "main")
        Write-Host "已从 main 创建 develop"
    }
} else {
    Invoke-Git @("checkout", "develop")
    Write-Host "本地 develop 已存在，直接使用"
}

$devBranches = @(
    @{ Name = "dev/liyilin-avl"; Owner = "M1 利亿林" },
    @{ Name = "dev/baiyifan-hash"; Owner = "M2 白意帆" },
    @{ Name = "dev/wangaohan-trie"; Owner = "M3 王傲寒" },
    @{ Name = "dev/liweiwei-heap"; Owner = "M4 黎微微" },
    @{ Name = "dev/maminghui-playlist"; Owner = "M5 马铭彗" },
    @{ Name = "dev/huanghongyan-history"; Owner = "M6 黄红艳" }
)

foreach ($item in $devBranches) {
    $branchName = $item.Name
    if (Test-GitBranch $branchName) {
        Write-Host "本地已存在，跳过：$branchName（$($item.Owner)）"
    } else {
        Invoke-Git @("checkout", "develop")
        if ($hasOrigin -and (Test-GitRemoteBranch $branchName)) {
            Invoke-Git @("checkout", "-b", $branchName, "--track", "origin/$branchName")
            Write-Host "已从 origin/$branchName 创建本地分支（$($item.Owner)）"
        } else {
            Invoke-Git @("checkout", "-b", $branchName)
            Write-Host "已从 develop 创建：$branchName（$($item.Owner)）"
        }
    }
}

Invoke-Git @("checkout", "develop")

if (-not $SkipPush -and $hasOrigin) {
    Invoke-Git @("push", "-u", "origin", "main")
    Invoke-Git @("push", "-u", "origin", "develop")
    foreach ($item in $devBranches) {
        Invoke-Git @("push", "-u", "origin", $item.Name)
    }
    Write-Host "已推送 main、develop 与六条 dev 分支"
} else {
    Write-Host "未推送。配置远程仓库后执行："
    Write-Host "  git push -u origin main"
    Write-Host "  git push -u origin develop"
    Write-Host "  git push -u origin --all"
}

Write-Host ""
Write-Host "当前本地分支："
Invoke-Git @("branch", "--list")

