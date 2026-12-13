#include "core.h"
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Failed: " #expr << " at " << __LINE__; return 1; } } while(false)
int main()
{
    using namespace core;
    const QRect left(-1920, 180, 1920, 1080), right(0, 0, 2560, 1440);
    auto canvas = bounds({left, right});
    CHECK(canvas == QRect(-1920,0,4480,1440));
    CHECK(viewport(left,canvas).right() == viewport(right,canvas).left());
    CHECK(viewport(left,canvas).y() == .125);
    CHECK(viewport(right,right) == QRectF(0,0,1,1));
    CHECK(viewport(left,{}).isEmpty());
    CHECK(scale({800,600},{1920,1080},true)==1.8);
    CHECK(scale({800,600},{1920,1080},false)==2.4);
    CHECK(scale({},{300,400},true)==0);
    CHECK(kind(QUrl("https://example.org/image.jpg"))==Invalid);
    CHECK(kind(QUrl("file://server/media.mp4"))==Invalid);
    CHECK(kind(QUrl("file:///test.MKV"))==Video);
    CHECK(kind(QUrl("file:///test.GIF"))==Gif);
    CHECK(kind(QUrl("file:///test.exe"))==Invalid);
    CHECK(kind(QUrl("qrc:/assets/Tide.jpg"))==Photo);
    CHECK(kind(QUrl("qrc:/other/Tide.jpg"))==Invalid);
    auto a=QUrl("file:///a.png"), b=QUrl("file:///b.mp4");
    auto p=plan({},Individual,"left",a,true);
    p=plan(p,Individual,"right",b,false);
    CHECK(assignment(p,"left")["url"]==a.toString());
    CHECK(assignment(p,"right")["url"]==b.toString());
    CHECK(assignment(p,"unknown").isEmpty());
    p=plan(p,Span,"right",b,true);
    CHECK(assignment(p,"left")==assignment(p,"right"));
    p=plan(p,Mirror,"left",a,false);
    CHECK(assignment(p,"right")["url"]==a.toString());
    p=plan(p,Individual,"right",b,true);
    CHECK(assignment(p,"left")["fit"].toBool());
    for (int i=0;i<32;i++)
        CHECK(shouldPause(i&1,i&2,i&4,i&8,i&16)==bool((i&1)||((i&6)==6)||((i&24)==24)));
    return 0;
}
