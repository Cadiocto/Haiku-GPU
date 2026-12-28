// SPDX-License-Identifier: MIT
// Runs after the linear-buffer tests. Use all seven clips in one GL context.
{
    AvPlaneUpload stream;
    unsigned submitted=0,negative=0;
    uint64_t checked=0;
    auto compose=[&](AVFrame* frame,unsigned index) {
        const int angle=index%2?270:90;
        const int width=frame->width,height=frame->height;
        // The CPU conversion is only an independent comparison image.
        std::vector<uint32_t> oracle(width*height);
        require(convertVideoBgra(frame,reinterpret_cast<uint8_t*>(oracle.data()),oracle.size()*4,width*4)
            ==Conversion::Complete,"CPU oracle");
        write();
        require(desk.begin(),"desktop begin");
        glDisable(GL_SCISSOR_TEST);
        clear(0x113557u);
        Ticket t{};
        require(desk.publish(t),"producer");
        read();
        VideoView v{};
        v.generation=generation;
        v.target={0,60,W,1080};
        v.visible[0]={0,60,800,1080};
        v.visible[1]={1000,60,W-1000,1080};
        v.count=2;
        for (int j=0;j<6;++j) {
            auto bad=*frame;
            switch(j) {
                case 0: bad.flags|=AV_FRAME_FLAG_CORRUPT; break;
                case 1: bad.color_range=AVCOL_RANGE_JPEG; break;
                case 2: bad.crop_left=1; break;
                case 3: bad.linesize[1]=1; break;
                case 4: bad.data[1]=bad.data[0]; break;
                case 5: bad.color_trc=AVCOL_TRC_SMPTE2084; break;
            }
            require(!stream.stage(&bad,v.planes) && !v.planes.y,"rejected plane");
            ++negative;
        }
        require(stream.stage(frame,v.planes),"upload AVFrame");
        av_frame_unref(frame);
        if (v.planes.v) {
            auto wrong=v;
            wrong.planes.v=v.planes.uv;
            require(!gl.draw(desk,t,generation,angle,&wrong) && desk.state()==State::Ready,"aliased V");
            ++negative;
        }
        require(gl.draw(desk,t,generation,angle,&v),"desktop AVFrame compose");
        _XImage* image=nullptr;
        if (windowed) {
            require(eglSwapBuffers(d,output) && eglWaitClient(),"window present");
            XSync(x11,0);
            image=XGetImage(x11,window,0,0,H,W,0xffffffUL,2);
            require(image,"window image");
        } else {
            glReadPixels(0,0,H,W,GL_BGRA,GL_UNSIGNED_BYTE,fb.data());
            require(glGetError()==GL_NO_ERROR,"pbuffer image");
        }
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
            const int dx=angle==90?H-1-y:y,dy=angle==90?x:W-1-x;
            const unsigned seen=image?unsigned(XGetPixel(image,dx,dy)):fb[(W-1-dy)*H+dx]&0xffffff;
            uint32_t wanted=0x113557u;
            if (in(v.visible[0],x,y) || in(v.visible[1],x,y)) {
                int sx=(x*2+1)*width/(2*W),sy=((y-60)*2+1)*height/(2*1080);
                wanted=oracle[sy*width+sx]&0xffffff;
            }
            require(wanted==seen,"decoded frame and occlusion");
        }
        if (image) XDestroyImage(image);
        checked+=W*H; ++submitted;
        write();
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (!desk.reclaim(t)) {
            require(desk.state()==State::Draining && std::chrono::steady_clock::now()<until,"fence");
            std::this_thread::yield();
        }
    };
    for (auto path:{"h2648.mkv","hevc8.mkv","vp98.mkv","av18.mkv","hevc10.mkv","vp910.mkv","av110.mkv"})
        require(decodeDesktopClip(path,compose)==16,"frame count");
    require(submitted==112 && checked==258048000 && negative==784,"totals");
    read();
    require(stream.close(),"AVFrame release");
    write();
    printf("PASS AVFRAME_GL frames=%u RGB=%llu negative=%u X11=%d VCS=NOT_RUN\n",submitted,
        static_cast<unsigned long long>(checked),negative,windowed);
}
