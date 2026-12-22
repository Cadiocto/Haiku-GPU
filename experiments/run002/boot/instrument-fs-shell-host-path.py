#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Apply diagnostic-only CP37-D instrumentation to pinned fs_shell sources."""
from pathlib import Path
import sys


def replace_once(text, old, new, label):
    count = text.count(old)
    if count != 1:
        raise SystemExit(f"{label}: expected exactly one source anchor, found {count}")
    return text.replace(old, new, 1)


def update(path, old, new, label):
    content = path.read_text()
    path.write_text(replace_once(content, old, new, label))
    print(f"CP37D_FS_SHELL_DIAGNOSTIC={label}:PASS")


os_root = Path(sys.argv[1])
fs_shell = os_root / "src/tools/fs_shell"
fssh_path = fs_shell / "fssh.cpp"
cp_path = fs_shell / "command_cp.cpp"

fssh_old = """\tfssh_status_t error = FSSH_B_OK;
\tif (directory[0] == ':') {
\t\tif (chdir(directory + 1) < 0)
\t\t\terror = fssh_get_errno();
\t} else
\t\terror = _kern_setcwd(-1, directory);
"""
fssh_new = """\tfssh_status_t error = FSSH_B_OK;
\tif (directory[0] == ':') {
\t\tif (chdir(directory + 1) < 0) {
\t\t\terror = fssh_get_errno();
\t\t\tfprintf(stderr, "CP37D_HOST_CD_RESULT=FAIL path=%s status=%d error=%s\\n",
\t\t\t\tdirectory + 1, (int)error, fssh_strerror(error));
\t\t} else {
\t\t\tchar hostCwd[4096];
\t\t\tif (getcwd(hostCwd, sizeof(hostCwd)) != NULL) {
\t\t\t\tfprintf(stderr, "CP37D_HOST_CD_RESULT=PASS path=%s cwd=%s\\n",
\t\t\t\t\tdirectory + 1, hostCwd);
\t\t\t} else {
\t\t\t\tfprintf(stderr, "CP37D_HOST_CD_RESULT=PASS path=%s cwd=<unavailable>\\n",
\t\t\t\t\tdirectory + 1);
\t\t\t}
\t\t}
\t} else
\t\terror = _kern_setcwd(-1, directory);
"""
update(fssh_path, fssh_old, fssh_new, "host-cd")

cp_text = cp_path.read_text()
host_node_old = """\t\tfAttrDir = fs_fopen_attr_dir(fd);
\t\tif (!fAttrDir)
\t\t\treturn fssh_get_errno();
"""
host_node_new = """\t\tfAttrDir = fs_fopen_attr_dir(fd);
\t\tif (!fAttrDir) {
\t\t\tfssh_status_t attrError = fssh_get_errno();
\t\t\tfprintf(stderr, "CP37D_HOST_ATTRDIR_RESULT=FAIL path=%s fd=%d status=%d error=%s\\n",
\t\t\t\tpath, fd, (int)attrError, fssh_strerror(attrError));
\t\t\treturn attrError;
\t\t}
\t\tfprintf(stderr, "CP37D_HOST_ATTRDIR_RESULT=PASS path=%s fd=%d\\n", path, fd);
"""
cp_text = replace_once(cp_text, host_node_old, host_node_new, "host-attrdir")

host_start = cp_text.index("class HostFSDomain : public FSDomain {")
host_end = cp_text.index("\n};", host_start) + len("\n};")
host = cp_text[host_start:host_end]

host = replace_once(host,
"""\t\tint fd = fssh_open(path, openMode);
\t\tif (fd < 0)
\t\t\treturn fssh_get_errno();
""",
"""\t\tint fd = fssh_open(path, openMode);
\t\tif (fd < 0) {
\t\t\tfssh_status_t openError = fssh_get_errno();
\t\t\tfprintf(stderr, "CP37D_HOST_FSDOMAIN_OPEN_RESULT=FAIL stage=fssh_open path=%s mode=%d status=%d error=%s\\n",
\t\t\t\tpath, openMode, (int)openError, fssh_strerror(openError));
\t\t\treturn openError;
\t\t}
""","host-open")
host = replace_once(host,
"""\t\tif (fssh_fstat(fd, &st) < 0) {
\t\t\tfssh_close(fd);
\t\t\treturn fssh_get_errno();
\t\t}
""",
"""\t\tif (fssh_fstat(fd, &st) < 0) {
\t\t\tfssh_status_t statError = fssh_get_errno();
\t\t\tfprintf(stderr, "CP37D_HOST_FSDOMAIN_OPEN_RESULT=FAIL stage=fssh_fstat path=%s fd=%d status=%d error=%s\\n",
\t\t\t\tpath, fd, (int)statError, fssh_strerror(statError));
\t\t\tfssh_close(fd);
\t\t\treturn statError;
\t\t}
""","host-fstat")
host = replace_once(host,
"""\t\t\tdefault:
\t\t\t\tfssh_close(fd);
\t\t\t\treturn FSSH_EINVAL;
""",
"""\t\t\tdefault:
\t\t\t\tfprintf(stderr, "CP37D_HOST_FSDOMAIN_OPEN_RESULT=FAIL stage=node_type path=%s mode=0x%x status=%d error=%s\\n",
\t\t\t\t\tpath, (unsigned)st.fssh_st_mode, (int)FSSH_EINVAL, fssh_strerror(FSSH_EINVAL));
\t\t\t\tfssh_close(fd);
\t\t\t\treturn FSSH_EINVAL;
""","host-node-type")
host = replace_once(host,
"""\t\tif (error != FSSH_B_OK) {
\t\t\tdelete node;
\t\t\treturn error;
\t\t}

\t\t_node = node;
""",
"""\t\tif (error != FSSH_B_OK) {
\t\t\tfprintf(stderr, "CP37D_HOST_FSDOMAIN_OPEN_RESULT=FAIL stage=HostNode_Init path=%s fd=%d status=%d error=%s\\n",
\t\t\t\tpath, fd, (int)error, fssh_strerror(error));
\t\t\tdelete node;
\t\t\treturn error;
\t\t}

\t\tfprintf(stderr, "CP37D_HOST_FSDOMAIN_OPEN_RESULT=PASS path=%s size=%lld\\n",
\t\t\tpath, (long long)st.fssh_st_size);
\t\t_node = node;
""","host-node-init")

create_start = host.index("\tvirtual fssh_status_t CreateFile(")
create_end = host.index("\n\tvirtual fssh_status_t CreateDirectory(", create_start)
create_method = host[create_start:create_end]
create_method = replace_once(create_method,
"""\t\tint fd = fssh_creat(path, st.fssh_st_mode & FSSH_S_IUMSK);
\t\tif (fd < 0)
\t\t\treturn fssh_get_errno();
""",
"""\t\tint fd = fssh_creat(path, st.fssh_st_mode & FSSH_S_IUMSK);
\t\tif (fd < 0) {
\t\t\tfssh_status_t createError = fssh_get_errno();
\t\t\tfprintf(stderr, "CP37D_HOST_CREATE_FILE_RESULT=FAIL stage=fssh_creat path=%s status=%d error=%s\\n",
\t\t\t\tpath, (int)createError, fssh_strerror(createError));
\t\t\treturn createError;
\t\t}
""","host-create")
create_method = replace_once(create_method,
"""\t\tfssh_status_t error = _ApplyStat(fd, st);
\t\tif (error != FSSH_B_OK) {
\t\t\tfssh_close(fd);
\t\t\treturn error;
\t\t}
""",
"""\t\tfssh_status_t error = _ApplyStat(fd, st);
\t\tif (error != FSSH_B_OK) {
\t\t\tfprintf(stderr, "CP37D_HOST_CREATE_FILE_RESULT=FAIL stage=ApplyStat path=%s fd=%d status=%d error=%s\\n",
\t\t\t\tpath, fd, (int)error, fssh_strerror(error));
\t\t\tfssh_close(fd);
\t\t\treturn error;
\t\t}
""","host-apply-stat")
create_method = replace_once(create_method,
"""\t\terror = file->Init(path, fd, st);
\t\tif (error != FSSH_B_OK) {
\t\t\tdelete file;
\t\t\treturn error;
\t\t}

\t\t_file = file;
""",
"""\t\terror = file->Init(path, fd, st);
\t\tif (error != FSSH_B_OK) {
\t\t\tfprintf(stderr, "CP37D_HOST_CREATE_FILE_RESULT=FAIL stage=HostFile_Init path=%s fd=%d status=%d error=%s\\n",
\t\t\t\tpath, fd, (int)error, fssh_strerror(error));
\t\t\tdelete file;
\t\t\treturn error;
\t\t}

\t\tfprintf(stderr, "CP37D_HOST_CREATE_FILE_RESULT=PASS path=%s\\n", path);
\t\t_file = file;
""","host-file-init")
host = host[:create_start] + create_method + host[create_end:]
cp_text = cp_text[:host_start] + host + cp_text[host_end:]
cp_text = replace_once(cp_text,
"""\terror = targetDomain->Open(target, FSSH_O_RDONLY | FSSH_O_NOTRAVERSE,
\t\ttargetNode);
\tNodeDeleter targetDeleter;
""",
"""\terror = targetDomain->Open(target, FSSH_O_RDONLY | FSSH_O_NOTRAVERSE,
\t\ttargetNode);
\tif (error != FSSH_B_OK) {
\t\tfprintf(stderr, "CP37D_COPY_TARGET_OPEN_FALLBACK path=%s status=%d error=%s\\n",
\t\t\ttarget, (int)error, fssh_strerror(error));
\t}
\tNodeDeleter targetDeleter;
""","copy-target-open")
cp_path.write_text(cp_text)
print("CP37D_FS_SHELL_DIAGNOSTIC=host-open-and-create-stages:PASS")
