param([Parameter(Mandatory=$true)][string]$Root)
$ErrorActionPreference = 'Stop'
# Read-only preflight. An operator provisions private local storage separately.
$item = Get-Item -LiteralPath $Root -Force
if (-not $item.PSIsContainer) { throw 'Queue root must be a directory' }
if ($item.FullName.StartsWith('\\')) { throw 'Network queue paths unsupported' }
$drive = [System.IO.DriveInfo]::new([System.IO.Path]::GetPathRoot($item.FullName))
if ($drive.DriveType -ne [System.IO.DriveType]::Fixed) { throw 'Fixed local storage required' }
$p = $item
while ($null -ne $p) {
  if (($p.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { throw 'Reparse point in queue path' }
  $p = $p.Parent
}
$me = [System.Security.Principal.WindowsIdentity]::GetCurrent().User.Value
$allowed = @($me, 'S-1-5-18', 'S-1-5-32-544')
$nodes = @($item) + @(Get-ChildItem -LiteralPath $item.FullName -Force -Recurse -ErrorAction Stop | Select-Object -First 4097)
if ($nodes.Count -gt 4096) { throw 'Queue ACL inventory exceeds limit' }
foreach ($node in $nodes) {
  if (($node.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { throw 'Reparse point in queue' }
  $acl = Get-Acl -LiteralPath $node.FullName
  $owner = $acl.GetOwner([System.Security.Principal.SecurityIdentifier]).Value
  if ($owner -notin $allowed) { throw 'Unexpected queue owner' }
  foreach ($rule in $acl.GetAccessRules($true,$true,[System.Security.Principal.SecurityIdentifier])) {
    if ($rule.AccessControlType -eq [System.Security.AccessControl.AccessControlType]::Allow -and $rule.IdentityReference.Value -notin $allowed) { throw 'Queue grants access to another principal' }
  }
}
Write-Output ('QUEUE_ACL_PRIVATE_CANDIDATE nodes=' + $nodes.Count)
