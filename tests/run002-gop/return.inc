// SPDX-License-Identifier: MIT
// Synthetic VM and real console implementation. No GPU or device mapping.
static void returnedRows(const char* mode)
{
    using namespace n150_gate;
    alignas(4096) static uint8_t frame[kLength],expected[kLength];
    PassiveCursor old{10,41,0,panel};
    PassiveFrame q{10,41,1,1,{{0,0,1200,1920}}};
    ReturnedCursor next{};
    const auto publish=[&](){return next.publish(q,frame,kLength);};
    memset(frame,0x55,kLength);
    assert(publish()!=B_OK && publishPassiveFrame(old,q,frame,kLength)==B_OK);
    assert(!next.arm(old,42,1,11));
    if (!strcmp(mode,"return-early")) assert(take()==0);
    else hold();
    assert(!next.arm(old,42,token,11));
    if (!strcmp(mode,"return-failed")) {
        emergency();
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
        assert(!next.arm(old,42,token,11) && publish()!=B_OK && (sample()&Revoked));
        puts("PASS no CPU receipt on revoked FINISH");
        return;
    }
    assert(service->finish(token)==0 && token==1 && sample()==Generation);
    const int initial=ranges;
    q.sequence=2;
    assert(publishPassiveFrame(old,q,frame,kLength)==B_BUSY);
    assert(!next.arm(old,41,token,11) && !next.arm(old,42,token+1,11));
    assert(!next.arm(old,42,token,0) && !next.arm(old,42,token+(1ull<<32),11));
    assert(next.arm(old,42,token,11) && !next.arm(old,43,token,11));
    q.generation=42;
    assert(publish()!=B_OK);
    q.sequence=1;
    q.rect[0].width=1199;
    assert(publish()==B_BAD_VALUE);
    q.rect[0].width=1200;
    ++next.epoch;
    assert(publish()!=B_OK);
    --next.epoch;
    ++next.cursor.publisher;
    ++q.publisher;
    assert(publish()!=B_OK);
    --next.cursor.publisher;
    --q.publisher;
    assert(!next.cursor.completed && ranges==initial && sample()==Generation);
    if (!strcmp(mode,"return-remap")) {
        assert(beginChange() && unmapped(panel) && mapped(false,panel));
        clear(Changing);
        assert(publish()!=B_OK && ranges==initial);
        puts("PASS FINISH cannot bless reused area id");
        return;
    }
    if (!strcmp(mode,"return-share")) {
        assert(service->share(panel)==0);
        const auto shared=sample();
        assert((shared&Shared) && publish()==B_BUSY && sample()==shared && ranges==initial);
        assert(take()==N150_GATE_ALIAS);
        puts("PASS FINISH and subsequent share preserve permanent history");
        return;
    }
    memset(frame,0xaa,kLength);
    if (!strcmp(mode,"return-race")) {
        status_t rc=B_OK;
        std::thread writing([&]{stopAtSpan=true; rc=publish();});
        {
            std::unique_lock<std::mutex> l(eventLock);
            changed.wait(l,[]{return blocked;});
            assert(sample()==(Generation|Writing|Changing));
            assert(!beginChange() && take()==N150_GATE_BUSY && service->share(panel)==N150_GATE_BUSY);
            emergency();
            released=true;
            changed.notify_all();
        }
        writing.join();
        assert(rc!=B_OK && !next.cursor.completed && ranges==initial+1);
        assert(sample()==(Generation|Revoked) && publish()!=B_OK);
        puts("PASS revoked after one returned row, no acknowledgment");
        return;
    }
    assert(publish()==B_OK && next.cursor.completed==1 && ranges==initial+1920);
    assert(!memcmp(frame,pixels,kLength) && publish()!=B_OK);
    memcpy(expected,frame,kLength);
    q.sequence=2;
    q.count=2;
    q.rect[0]={1186,1915,14,5};
    q.rect[1]={1,2,7,9};
    memset(frame,0x27,kLength);
    for (unsigned i=0;i<2;++i) {
        const auto r=q.rect[i];
        for (unsigned y=r.y;y<r.y+r.height;++y) {
            unsigned pos=y*4800+r.x*4;
            memcpy(expected+pos,frame+pos,r.width*4);
        }
    }
    assert(publish()==B_OK && next.cursor.completed==2 && !memcmp(expected,pixels,kLength));
    assert(ranges==initial+1934 && sample()==Generation && !canClone(panel));
    q.sequence=3;
    assert(take()==0 && token==2 && publish()!=B_OK && service->finish(token)==0);
    assert(publish()==B_BUSY && next.cursor.completed==2 && sample()==2*Generation);
    printf("PASS %s FINISH=OK pre=55 full=aa dirty=27 spans=1934 stale=refused GPU=NOT_RUN\n",mode);
}
