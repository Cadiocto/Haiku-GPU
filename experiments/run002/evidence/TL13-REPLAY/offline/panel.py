# SPDX-License-Identifier: MIT
# Injected by adapt.py into the pinned decoder, using its validated Elf and cfg.
def panel_paths(e, name, rows):
    out,reach = cfg(rows,e.pcs[name])
    def find(pattern):
        return [i for i,row in enumerate(rows) if re.search(pattern,row)]
    def logged(fmt):
        ref,reg = unique(e.refs(rows,fmt),'panel format')
        require(reg=='rdi','panel format register')
        call = unique((i for i in range(ref+1,ref+6) if edge([rows[i]],'dprintf')),
                      'panel dprintf')
        return ref,call
    enter,log = logged(b'%sn150_route stage=exercise_enter end\n\0')
    denied,rejection = logged(b'n150_session_refused stage=panel reason=invalid_or_changed\n\0')
    require(not list(e.refs(rows,b'n150_route stage=exercise_enter\n\0')),'stale route')
    callback = unique((i for i in find(r'^callq? \*0x18\(%r\w+\)$') if 0<i-log<6),
                      'start_once slot after panel logger')
    gets = list(e.lookups(rows,EXERCISE,'get_module'))
    sid = list(e.lookups(rows,SID))
    require(len(sid)==2 and len(gets) in (1,2), 'session and exercise lookups')
    site = unique((i for i in gets if callback in reach(i)), 'active exercise lookup')
    live = reach(0)
    require(set([enter,log,denied,rejection,callback,*gets,*sid])<=live, 'unreachable panel sites')
    require(callback not in reach(denied) and all(callback not in reach(i) for i in out[callback]),
            'rejected or repeated panel activation')
    put = unique((i for i in reach(callback) & reach(denied) if edge([rows[i]],'put_module')
                  and all(not any(not out[j] for j in reach(origin,{i}))
                          for origin in (callback,rejection))),
                 'common exercise release')
    for origin in (callback,rejection):
        require(not any(not out[i] for i in reach(origin,{put})), 'missing put_module on panel path')
    require(all(put not in reach(i) for i in out[put]), 'repeated release')
    def mandatory(index):
        require(callback not in reach(0,{index}), 'panel guard bypass '+str(index))
    checks=[]
    def condition(i,equal):
        j=i+1
        require(len(out[j])==2 and j+1 in out[j], 'panel guard edges '+str(i))
        op = rows[j].split()[0]
        require(op in ('je','jne'),'unsupported panel comparison')
        target,=out[j]-{j+1}
        good,bad = (target,j+1) if (op=='je')==equal else (j+1,target)
        require(callback in reach(good) and callback not in reach(bad),
                'inverted guard at '+str(i))
        checks.append(j)
    for i in [*sid,site,enter,log]:
        mandatory(i)
    for i in sid:
        guard = unique((j for j in find(r'^cmpq \$0x10,-0x[0-9a-f]+\(%rbp\)$')
                        if 0<j-i<9), 'SID length check')
        mandatory(guard)
        condition(guard,True)
    prefixes = find(r'^movabs \$0x6469735f3035316e,')
    require(len(prefixes)==2, 'two SID prefixes')
    for i in prefixes: mandatory(i)
    length = unique(find(r'^cmp \$0x2b,'),'43-byte prefix comparison')
    mandatory(length)
    valid = unique((i for i in find(r'^cmpq \$0x0,0x18\(%r\w+\)') if 0<enter-i<7),
                   'start_once null check')
    once = unique(find(r'^cmpb \$0x0,.*::sExerciseChecked>'),'exercise once guard')
    latch = unique(find(r'^movb \$0x1,.*::sExerciseChecked>'),'exercise latch')
    mandatory(latch)
    resident = unique((i for i in find(r'^cmpb \$0x0,0x2d\(%r\w+\)$')
                       if latch in reach(i) and callback not in reach(0,{i})), 'nativeBcs reopen guard')
    for i in (once,resident,valid):
        mandatory(i)
        condition(i,i!=valid)
    require(rows[resident-1].endswith(' <sPanel>') and rows[resident-1].split(',')[-1].split()[0]
            ==rows[resident].split('(')[1].split(')')[0], 'nativeBcs field outside sPanel')
    mandatory(resident-1)
    return checks,dict(get=site,sid=sid,latch=latch,resident=resident,enter=enter,log=log,
                denied=denied,callback=callback,puts=[put])


def check_display(e, name='device_open'):
    rows=e.dis(name)
    checks,result=panel_paths(e,name,rows)
    for j in checks:
        changed=rows.copy()
        changed[j]=('jne ' if rows[j].startswith('je ') else 'je ')+rows[j].split(' ',1)[1]
        try:
            panel_paths(e,name,changed)
        except ValueError as exc:
            require(str(exc).startswith('inverted guard at '),'unexpected panel rejection')
            print('REJECT decoded panel inversion',hex(e.pcs[name][j]))
        else:
            raise ValueError('accepted inverted panel guard '+str(j))
    return result
