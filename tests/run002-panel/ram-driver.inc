// SPDX-License-Identifier: MIT
// No renderer adapter. This branch calls the real panel device hooks.
static n150_panel::State ramState{};
static n150_panel::Request ramFrame{};
static void inspectPanel()
{
    assert(device_ioctl(published,n150_panel::Query,&ramState,sizeof(ramState))==B_OK);
    assert(ramState.version==n150_panel::Version && ramState.cloneStatus==B_OK);
}
static void submitPanel(uint32 op)
{
    assert(device_ioctl(published,op,&ramFrame,sizeof(ramFrame))==B_OK);
    assert(!clones && !n150_gate::canClone(17) && !n150_gate::canClone(9));
}
static void prepareRam()
{
    ramTeam=53;
    sConsole={9,1200,1920,32,4,4800,uintptr_t(gop)};
    n150_mapping d{};
    assert(device_ioctl(published,N150_CLONE_PANEL,&d,sizeof(d))==B_OK);
    assert(d.area==30 && d.stride==4800 && client==image[0] && client!=primary);
    inspectPanel();
    assert(ramState.phase==n150_panel::Cpu && !ramState.completed);
    memcpy(client,gop,bytes);
    ++client[0];
    ramFrame={ramState.generation,1,0,0,1200,1920};
    submitPanel(n150_panel::Publish);
    assert(!starts && !held && spans==1920 && !memcmp(gop,client,bytes));
}
BRIDGE void handoffDesktop()
{
    ramFrame={ramState.generation,1,0,0,0,0};
    submitPanel(n150_panel::Start);
    inspectPanel();
    assert(held && starts==1 && ramState.startStatus==B_OK && ramState.bindStatus==B_OK);
    assert(ramState.phase==n150_panel::Online && ramState.completed==1);
    ramFrame={ramState.generation,2,1199,1919,1,1};
    ++client[words-1];
    submitPanel(n150_panel::Publish);
    assert(spans==1921 && !memcmp(gop,client,bytes));
}
BRIDGE int stopDisplay()
{
    ramFrame={ramState.generation,2,0,0,0,0};
    submitPanel(n150_panel::Stop);
    inspectPanel();
    assert(ramState.phase==n150_panel::Returned && !ramState.completed);
    assert(ramState.generation>ramFrame.generation && ramState.resumeStatus==B_OK);
    assert(!held && panelReturned() && ramState.stopStatus==B_OK);
    ramFrame={ramState.generation,1,0,0,1200,1920};
    for (unsigned i=0;i<words;++i) client[i]=0x1234abcd+i;
    submitPanel(n150_panel::Publish);
    assert(!memcmp(gop,client,bytes));
    ramFrame={ramState.generation,2,1199,1919,1,1};
    ++client[words-1];
    submitPanel(n150_panel::Publish);
    assert(!memcmp(gop,client,bytes) && spans==3842);
    const auto rc=device_free(published);
    assert(rc==B_OK && !panelLive && !cloneLive && !clones && freed==2);
    printf("RAM_DRIVER boot_load=0 active_spans=1 returned=2304000 dirty=1 panel_clones=0 GPU=NOT_RUN\n");
    return rc;
}
