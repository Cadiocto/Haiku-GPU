// SPDX-License-Identifier: MIT
// Window memory and BRegion fixtures. The methods compiled below this file
// are extracted from the actual patched Compositor and HWInterface.
#ifndef REAL_REGION
constexpr int B_OK=0;
using std::max;
using std::min;
#define max_c max
#define min_c min
#endif
struct WindowBuffer {
	int left,top,w,h,pitch;
	bool valid=true;
	std::vector<uint32> pixels;
	WindowBuffer(int x,int y,int width,int height,int stride,uint32 seed)
		:left(x),top(y),w(width),h(height),pitch(stride),pixels(stride*height,0xdeadbeef)
	{
		assert(stride>=width);
		for (int j=0;j<h;++j)
			for (int i=0;i<w;++i) pixels[j*pitch+i]=seed+uint32(j*w+i);
	}
	int InitCheck() const { return valid ? B_OK : -1; }
	BRect Frame() const { return {float(left),float(top),float(left+w-1),float(top+h-1)}; }
	const uint8* PixelAt(int x,int y) const {
		assert(Frame().Contains({float(x),float(y),float(x),float(y)}));
		return reinterpret_cast<const uint8*>(pixels.data()+(y-top)*pitch+(x-left));
	}
	uint32 BytesPerRow() const { return 4*pitch; }
};
struct Window {
	WindowBuffer buffer;
	bool direct=false;
	Window* ServerWindow() { return this; }
	Window* BufferInterface() { return this; }
	const WindowBuffer& Buffer() const { return buffer; }
	bool IsDirectlyAccessing() const { return direct; }
};
struct Desktop {
	AccelerantHWInterface* card;
	AccelerantHWInterface* HWInterface() { return card; }
};
struct Compositor {
	struct Layer {
		Window* window;
		BRegion region,shadow,opaque,clear,edge,tinted,cpuOpaque,glass;
		bool splitOpaque=false;
		uint8 alpha=255,tintAlpha=255;
		void* wobble=nullptr;
		explicit Layer(Window* w):window(w) {
			for (auto* p:{&region,&shadow,&opaque,&clear,&edge,&tinted,&glass}) p->MakeEmpty();
		}
	};
	Desktop* fDesktop;
	RenderingBuffer* fBandTarget;
	rgb_color fBandColor{0x12,0x34,0x56,0x88};
	bool fBandHasGlass=false;
	size_t fBandLayerCount=0;
	Layer* fLayers[2]{};
	const BRegion* fBandBackground=nullptr;
	BRegion fCpuBackground{};
	int fEdgePixels=0;
	// Fragment tests execute the stock bands for opaque and alpha only.
	void _DrawWobble(...) { abort(); }
	void _SavePixels(...) { abort(); }
	void _MixEdges(...) { abort(); }
	void _Blur(...) { abort(); }
	void _DrawShadow(...) { abort(); }
	void _BlendPixels(...) { abort(); }
	void _BlendEdges(...) { abort(); }
	void _DrawBand(const BRect&,std::vector<uint8>&);
	bool _TryDesktopLayers(BRegion&);
	void _Copy(RenderingBuffer*,Window*,const BRegion&);
	void _Fill(RenderingBuffer*,const BRegion&,const rgb_color&);
	void _Blend(RenderingBuffer*,Window*,const BRegion&,uint8);
};
