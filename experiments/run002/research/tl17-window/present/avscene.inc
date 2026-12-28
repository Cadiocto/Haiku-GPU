// SPDX-License-Identifier: MIT
// Runs after the linear-buffer tests. Use all seven clips in one GL context.
{
    AvPlaneUpload stream;
    unsigned submitted=0,negative=0,nv12=0,p010=0,cropNegative=0;
    uint64_t checked=0;
    auto compose=[&](AVFrame* frame,unsigned index,bool cropped) {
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
        // Preserve the original uncropped comparison for every clip.
        // Exercise odd luma origins and edge texels on NV12 and P010.
        Box picture{0,0,width,height};
        if (cropped) {
            require(frame->format==AV_PIX_FMT_P010LE || frame->format==AV_PIX_FMT_NV12,
                "semiplanar format");
            if (frame->format==AV_PIX_FMT_P010LE) ++p010;
            else ++nv12;
            const int left=index%4+1,top=(index/4)%4+1;
            const int right=(index&1)?3:0,bottom=(index&2)?5:0;
            picture={left,top,width-left-right,height-top-bottom};
            frame->crop_left=left; frame->crop_right=right;
            frame->crop_top=top; frame->crop_bottom=bottom;
            require(!stream.stage(frame,v.planes) && !v.planes.y,"crop metadata required");
            for (int j=0;j<7;++j) {
                auto bad=*frame;
                switch(j) {
                    case 0: bad.crop_left=SIZE_MAX; break;
                    case 1: bad.crop_right=SIZE_MAX; break;
                    case 2: bad.crop_top=SIZE_MAX; break;
                    case 3: bad.crop_bottom=SIZE_MAX; break;
                    case 4: bad.crop_bottom=height-top; break;
                    case 5: bad.crop_right=width-left; break;
                    case 6: bad.hw_frames_ctx=bad.buf[0]; break;
                }
                v.picture={1,1,1,1}; v.planes.y=1;
                require(!stream.stage(&bad,v) && !v.planes.y && !v.picture.w,"invalid crop");
                ++cropNegative;
            }
        }
        require(stream.stage(frame,v) && v.picture.x==picture.x && v.picture.y==picture.y
            && v.picture.w==picture.w && v.picture.h==picture.h,"upload AVFrame and crop");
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
                int sx=picture.x+(x*2+1)*picture.w/(2*W);
                int sy=picture.y+((y-60)*2+1)*picture.h/(2*1080);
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
    auto exercise=[&](AVFrame* source,unsigned index) {
        // This conversion is a test fixture. The uploader itself receives
        // padded semiplanar storage and never builds an intermediate RGB.
        const bool ten=source->format==AV_PIX_FMT_YUV420P10LE;
        require(ten || source->format==AV_PIX_FMT_YUV420P,"planar decoder input");
        AVFrame* semi=av_frame_alloc();
        require(semi,"semiplanar allocation");
        semi->width=source->width; semi->height=source->height;
        semi->format=ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
        require(av_frame_get_buffer(semi,512)==0 && av_frame_copy_props(semi,source)==0,
            "semiplanar storage");
        for (int p=0;p<3;++p) {
            const unsigned plane=p?1:0;
            for (int y=0;y<(source->height>>(p!=0));++y) {
                auto* dst=semi->data[plane]+y*semi->linesize[plane];
                const auto* src=source->data[p]+y*source->linesize[p];
                for (int x=0;x<(source->width>>(p!=0));++x) {
                    const unsigned at=p?2*x+p-1:x;
                    if (ten) {
                        unsigned sample=(src[x*2]+(unsigned(src[x*2+1])<<8))<<6;
                        dst[2*at]=uint8_t(sample);
                        dst[2*at+1]=uint8_t(sample>>8);
                    } else dst[at]=src[x];
                }
            }
        }
        compose(source,index,false);
        compose(semi,index,true);
        av_frame_free(&semi);
    };
    for (auto path:{"h2648.mkv","hevc8.mkv","vp98.mkv","av18.mkv","hevc10.mkv","vp910.mkv","av110.mkv"})
        require(decodeDesktopClip(path,exercise)==16,"frame count");
    require(submitted==224 && checked==516096000 && negative==1456 && nv12==64 && p010==48
        && cropNegative==784,"totals");
    printf("PASS AVFRAME_CROP NV12=%u P010=%u cases=%u invalid=%u\n",nv12,p010,nv12+p010,cropNegative);
    read();
    require(stream.close(),"AVFrame release");
    write();
    printf("PASS AVFRAME_GL frames=%u RGB=%llu negative=%u X11=%d VCS=NOT_RUN\n",submitted,
        static_cast<unsigned long long>(checked),negative,windowed);
}
