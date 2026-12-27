# SPDX-License-Identifier: MIT
# Injected into the TL14 reader by adapt.py. GCC lays out the recheck
# before the first ioctl. Prove the two paths by their targets and operands.
def cli_sessions(e, r):
    pcs = e.pcs['inspectLedger']
    out, reach = cfg(r, pcs)
    live = reach(0)

    def target(i, op):
        require(i in live and r[i].startswith(op+' '), 'SID branch '+op)
        return unique(out[i]-{i+1}, 'SID branch destination')

    def mandatory(start, finish, guards):
        require(start in live and finish in reach(start), 'unreachable SID path')
        for i in guards:
            require(finish not in reach(start, {i}), 'SID bypass at '+hex(pcs[i]))

    def call(i, name):
        require(i in live and r[i].startswith('call ') and edge([r[i]], name),
                'SID call '+name)

    def ref(i, reg, text):
        require((i, reg) in e.refs(r, text), 'SID format or argument '+str(text))

    op = 'mov $0x4e313508,%esi'
    sites = [i for i, row in enumerate(r) if row == op]
    require(len(sites) == 2, 'SID ioctl count')
    # Each allowed setup is a straight-line block, from errno() to the
    # ioctl. This excludes a size, destination or opcode clobber in between.
    calls = {}
    fd = unique((i for i, row in enumerate(r) if row == 'mov %edi,%ebx'), 'SID saved fd')
    for i in sites:
        j = next((k for k in range(i+1, len(r)) if r[k].startswith('call ')), None)
        require(j is not None, 'missing SID ioctl')
        call(j, '__ioctl')
        require(r[j+1] == 'test %eax,%eax', 'SID ioctl status')
        first = r[j+2].startswith('je ')
        reg = '%r12' if first else '%r13'
        start = j - (7 if first else 6)
        call(start-1, '_errnop')
        arg = unique((row for row in r[start:j] if row.startswith('lea ')), 'SID destination')
        m = re.fullmatch(r'lea (-0x[0-9a-f]+)\(%rbp\),'+reg, arg)
        require(m and first not in calls, 'SID stack operand')
        expected = (['xor %edx,%edx', arg, 'mov %ebx,%edi', 'mov %edx,(%rax)',
                     'mov $0x18,%ecx', 'mov %r12,%rdx', op] if first else
                    ['mov $0x18,%ecx', op, 'mov %ebx,%edi', 'mov %r13d,(%rax)',
                     arg, 'mov %r13,%rdx'])
        require(r[start:j] == expected, 'SID ioctl argument setup')
        mandatory(0, j, [fd, *range(start-1, j)])
        calls[first] = (j, int(m[1], 16))
    a, original = calls[True]
    b, after = calls[False]
    require(abs(original-after) >= 24 and b in reach(a) and a not in reach(b),
            'SID recheck order or overlapping buffers')
    header = target(a+2, 'je')
    require(r[header] == f'cmpl $0x1,{original:#x}(%rbp)' and
            r[header+2] == f'cmpl $0x18,{original+4:#x}(%rbp)' and
            target(header+1, 'jne') == target(header+3, 'jne'), 'SID v1 header')
    require(r[b+3:b+7] == [f'lea {original:#x}(%rbp),%rbx', 'mov $0x18,%edx',
                           'mov %r13,%rsi', 'mov %rbx,%rdi'], 'SID comparison operands')
    call(b+7, 'memcmp')
    require(r[b+8] == 'test %eax,%eax', 'SID comparison status')
    accept = target(b+9, 'je')
    ref(b+10, 'rbx', b'session' + bytes(1))
    ref(b+14, 'rdx', b'snapshot_mismatch' + bytes(1))
    call(b+15, 'Views::reject')
    mandatory(b, accept, range(b, b+10))
    for bad in (target(b+2, 'jne'), b+10):
        require(accept not in reach(bad) and b+15 in reach(bad), 'SID mismatch accepted')

    # The same encoded SID feeds the build announcement and the session
    # line. Both go to stdout before the bound ledger can be polled.
    line, arg = unique(e.refs(r, b'candidate_session_v1=%s\n\0'), 'session line')
    origin = unique((i for i, reg in e.refs(r, b'candidate_telemetry=14 build=')
                     if reg == 'rdx'), 'bound telemetry line')
    require(arg == 'rdx' and origin < line, 'SID line order')
    addr = int(r[origin].split('# ')[1].split()[0], 16)
    fmt = b'candidate_telemetry=14 build=' + b'[0-9a-f]{40}' + b' sid=%s\n\0'
    require(re.fullmatch(fmt, e.ptr(addr, 78)), 'SID build format')
    encode = origin-5
    call(encode, 'n150_session_hex')
    require(r[encode-4] == 'mov %r12,%rdi' and r[encode-2] == 'mov %rax,%rsi' and
            r[encode-1].startswith('mov %rax,-0x'), 'SID encoder arguments')
    spill = r[encode-1].split(',', 1)[1]
    require(r[origin-1] == r[line-2] == 'mov '+spill+',%rcx', 'different SID arguments')
    require(r[origin-4:origin-1] == ['mov $0x80,%esi', 'mov %r14,%rdi', 'xor %eax,%eax']
            and r[line+1:line+4] == ['xor %eax,%eax', 'mov $0x40,%esi', 'mov %r12,%rdi'],
            'SID format buffers')
    for i, reg in ((origin+1, '%r14'), (line+4, '%r12')):
        call(i, 'snprintf')
        require(r[i+1] == 'mov '+reg+',%rdi' and r[i+3].endswith(' <stdout>')
                and r[i+4] == 'mov (%rax),%rsi', 'SID output buffer')
        call(i+5, 'fputs')
    call(line+14, 'fflush')
    mandatory(0, line+14, [a, a+2, *range(header, header+4), encode, origin, origin+1,
                           origin+6, line, line+4, line+9])
    require(all(line+14 not in reach(bad) for bad in (a+3, target(header+1, 'jne'))),
            'rejected SID emitted')
    return a, b, origin, line


def check_cli_sessions(user):
    r = user.dis('inspectLedger')
    a, b, origin, line = cli_sessions(user, r)
    mutations = [(a-1, 'mov $0x4e313509,%esi'), (b-6, 'mov $0x10,%ecx'),
                 (b-1, 'mov %r12,%rdx'), (b+4, 'mov $0x10,%edx'),
                 (b+9, r[b+9].replace('je ', 'jne ')), (origin+6, 'nop'),
                 (line-2, 'xor %ecx,%ecx'), (line+4, 'nop'), (line+9, 'nop')]
    for at, row in mutations:
        changed = r.copy()
        changed[at] = row
        try:
            cli_sessions(user, changed)
        except ValueError:
            continue
        raise ValueError('accepted CLI mutation at '+hex(user.pcs['inspectLedger'][at]))
    print('SID_CLI=bound telemetry+session recheck=memcmp24 rejected_mutations='+str(len(mutations)))
