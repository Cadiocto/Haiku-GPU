// SPDX-License-Identifier: MIT
// Native BGLView probe; passing pixels does not prove a hardware renderer.
#include <Application.h>
#include <GLView.h>
#include <Window.h>
#include <stdio.h>
#include <stdlib.h>

class ProbeView final : public BGLView {
public:
	ProbeView(BRect bounds)
		: BGLView(bounds, "probe", B_FOLLOW_NONE, B_WILL_DRAW, BGL_RGB | BGL_SINGLE)
	{
	}

	void Draw(BRect) override
	{
		if (fRan)
			return;
		fRan = true;
		LockGL();
		const GLubyte* vendor = glGetString(GL_VENDOR);
		const GLubyte* renderer = glGetString(GL_RENDERER);
		const GLubyte* version = glGetString(GL_VERSION);
		if (vendor == nullptr || renderer == nullptr || version == nullptr) {
			fprintf(stderr, "FAIL: no current OpenGL context\n");
			UnlockGL();
			exit(2);
		}
		printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",
			(const char*)vendor, (const char*)renderer, (const char*)version);
		glViewport(0, 0, 64, 64);
		glDisable(GL_DITHER);
		glDisable(GL_BLEND);
		glClearColor(0, 0, 1, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		glColor3f(1, 0, 0);
		glBegin(GL_TRIANGLES);
		glVertex2f(-0.75f, -0.75f);
		glVertex2f(0.75f, -0.75f);
		glVertex2f(0, 0.75f);
		glEnd();
		glFinish();

		GLubyte center[4] = {}, corner[4] = {};
		glReadPixels(32, 30, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, center);
		glReadPixels(1, 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner);
		const GLenum error = glGetError();
		UnlockGL();
		const bool ok = error == GL_NO_ERROR && center[0] >= 240
			&& center[1] <= 15 && center[2] <= 15 && corner[2] >= 240
			&& corner[0] <= 15 && corner[1] <= 15;
		printf("center=%u,%u,%u corner=%u,%u,%u GL_error=0x%x\n",
			unsigned(center[0]), unsigned(center[1]), unsigned(center[2]),
			unsigned(corner[0]), unsigned(corner[1]), unsigned(corner[2]),
			unsigned(error));
		printf("%s: BGLView pixel check. GPU execution not established by this probe.\n",
			ok ? "PASS" : "FAIL");
		fflush(stdout);
		exit(ok ? 0 : 1);
	}
private:
	bool fRan = false;
};

class ProbeApp final : public BApplication {
public:
	ProbeApp() : BApplication("application/x-vnd.N150-run002-gl-probe") {}

	void ReadyToRun() override
	{
		BWindow* window = new BWindow(BRect(40, 40, 103, 103), "RUN002 GL",
			B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_QUIT_ON_WINDOW_CLOSE);
		window->AddChild(new ProbeView(window->Bounds()));
		window->Show();
	}
};

int main()
{
	ProbeApp app;
	app.Run();
	fputs("FAIL: window closed before pixel verification\n", stderr);
	return 2;
}
