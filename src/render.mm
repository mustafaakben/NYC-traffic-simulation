// Headless perspective render. Standard Apple Metal and Core Graphics.
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
#include "actors.h"
#include <chrono>
struct Uni {
    M mvp, lightMap;
    F eye, sun, size, params;
};
struct View {
    float x = 0, y = 152, yaw = -9, el = 70, alt = 116, fov = 46, focus = 1, brightness = 1;
};
M rows(F a, F b, F c, F d) {
    return simd_transpose(M{a, b, c, d});
}
F plane(V basis, V p) {
    return vec(basis, -product(basis, p));
}
struct Camera {
    Uni u;
    V center, r, top, back, eye;
    float fh, fw, span, shadowHalf;
    Camera(View v, int w, int h, int dep) {
        float el = v.el * PI / 180, yaw = v.yaw * PI / 180;
        fh = tanf(v.fov * PI / 360);
        fw = fh * w / h;
        r = V{cosf(yaw), sinf(yaw), 0};
        top = V{-sinf(yaw) * sinf(el), cosf(yaw) * sinf(el), cosf(el)};
        back = cross(r, top);
        center = V{v.x, v.y, 0};
        float target = v.alt / back.z;
        eye = center + back * target;
        F depth = plane(-back, eye);
        u.mvp = rows(plane(r, eye) / fw, plane(top, eye) / fh, depth * 1.001f - F{0, 0, 0, 1.001f},
                     depth);
        V sun = unit(V{-.351f, -.724f, 1.11f});
        u.eye = vec(eye, target);
        u.sun = vec(sun, 1);
        V axis = unit(cross(Z, sun)), orth = cross(sun, axis);
        span = target * fh;
        shadowHalf = max(46.f, span * 1.522f + 23);
        float texel = 2 * shadowHalf / dep;
        V cp = axis * (roundf(product(center, axis) / texel) * texel) +
               orth * (roundf(product(center, orth) / texel) * texel);
        u.lightMap = rows(plane(axis, cp) / shadowHalf, plane(orth, cp) / shadowHalf,
                          vec(-sun / 1100, .5f + product(center, sun) / 1100), F{0, 0, 0, 1});
        u.size = F{float(w), float(h), float(dep), (.012f + .41f * texel) / 1100};
        u.params = F{float(h) / (2 * fh), texel, v.focus * h / 1350.f, v.brightness};
    }
    bool visible(const Mesh& m) const {
        V d = m.center - eye;
        float z = -product(back, d);
        if (z + m.radius < 1)
            return false;
        return fabsf(product(r, d)) < fw * z + m.radius * 1.26f + 3 &&
               fabsf(product(top, d)) < fh * z + m.radius * 1.26f + 3;
    }
    V project(V p, float w, float h) const {
        F q = simd_mul(u.mvp, vec(p, 1));
        return V{(1 + q.x / q.w) * .5f * w, (1 - q.y / q.w) * .5f * h, q.w};
    }
};
@interface Pipeline : NSObject
@end
@implementation Pipeline
@end
static NSString* ns(string path) {
    return [NSString stringWithUTF8String:path.c_str()];
}
static float envf(const char* n, float df) {
    const char* p = getenv(n);
    return p ? atof(p) : df;
}
struct GPU {
    id<MTLDevice> gpu;
    id<MTLLibrary> lib;
    id<MTLCommandQueue> queue;
    id<MTLBuffer> verts, models, raw;
    id<MTLDepthStencilState> zTest;
    id<MTLRenderPipelineState> fill, sm, post;
    id<MTLTexture> col, out, shadow, zTex;
    int w, h, tw, th, sh, pitch;
    id<MTLTexture> makeTex(int w, int h, MTLPixelFormat format) {
        auto desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                                       width:w
                                                                      height:h
                                                                   mipmapped:NO];
        desc.storageMode = MTLStorageModePrivate;
        desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        id<MTLTexture> t = [gpu newTextureWithDescriptor:desc];
        assert(t);
        return t;
    }
    id<MTLRenderPipelineState> pipeline(NSString* vs, NSString* fs, MTLPixelFormat cf,
                                        MTLPixelFormat z) {
        auto d = [MTLRenderPipelineDescriptor new];
        NSError* err = nil;
        d.vertexFunction = [lib newFunctionWithName:vs];
        if (fs)
            d.fragmentFunction = [lib newFunctionWithName:fs];
        d.depthAttachmentPixelFormat = z;
        d.colorAttachments[0].pixelFormat = cf;
        auto p = [gpu newRenderPipelineStateWithDescriptor:d error:&err];
        if (!p) {
            NSLog(@"%@", err);
            exit(3);
        }
        return p;
    }
    GPU(int width, int height) : w(width), h(height) {
        float scale = envf("AA", 1.3333333f);
        tw = roundf(w * scale);
        th = roundf(h * scale);
        gpu = MTLCreateSystemDefaultDevice();
        assert(gpu);
        queue = [gpu newCommandQueue];
        NSError* err = nil;
        NSString* source = [NSString stringWithContentsOfFile:@"src/city.metal"
                                                     encoding:NSUTF8StringEncoding
                                                        error:&err];
        if (err) {
            NSLog(@"%@", err);
            exit(3);
        }
        lib = [gpu newLibraryWithSource:source options:nil error:&err];
        if (!lib) {
            NSLog(@"%@", err);
            exit(3);
        }
        MTLDepthStencilDescriptor* zs = [MTLDepthStencilDescriptor new];
        zs.depthCompareFunction = MTLCompareFunctionLess;
        zs.depthWriteEnabled = YES;
        zTest = [gpu newDepthStencilStateWithDescriptor:zs];
        sm = pipeline(@"shadow", nil, MTLPixelFormatInvalid, MTLPixelFormatDepth32Float);
        fill = pipeline(@"geom", @"surface", MTLPixelFormatRGBA16Float, MTLPixelFormatDepth32Float);
        post = pipeline(@"full", @"finish", MTLPixelFormatRGBA8Unorm, MTLPixelFormatInvalid);
        sh = int(envf("SHMAP", 4096));
        col = makeTex(tw, th, MTLPixelFormatRGBA16Float);
        zTex = makeTex(tw, th, MTLPixelFormatDepth32Float);
        shadow = makeTex(sh, sh, MTLPixelFormatDepth32Float);
        out = makeTex(w, h, MTLPixelFormatRGBA8Unorm);
        pitch = ((w * 4 + 255) / 256) * 256;
        raw = [gpu newBufferWithLength:pitch * h options:MTLResourceStorageModeShared];
        verts = [gpu newBufferWithBytes:vertices.data()
                                 length:vertices.size() * sizeof(Vertex)
                                options:MTLResourceStorageModeShared];
        models = [gpu newBufferWithLength:sizeof(Instance) * 32768
                                  options:MTLResourceStorageModeShared];
        assert(verts && models && raw);
        fprintf(stderr, "GPU %s · %d×%d from %d×%d, %lu triangles\n", gpu.name.UTF8String, w, h, tw,
                th, vertices.size() / 3);
    }
    void image(const Camera& cam, unsigned char* dest) {
        auto buffer = [queue commandBuffer];
        const Uni& u = cam.u;
        size_t base = 0;
        for (auto& g : groups) {
            if (!g.copies.empty())
                memcpy((char*)models.contents + sizeof(Instance) * base, g.copies.data(),
                       g.copies.size() * sizeof(Instance));
            base += g.copies.size();
            assert(base < 32768);
        }
        for (int pass = 0; pass <= 2; pass++) {
            auto d = [MTLRenderPassDescriptor renderPassDescriptor];
            auto dep = d.depthAttachment;
            if (pass != 2) {
                dep.texture = pass ? zTex : shadow;
                dep.loadAction = MTLLoadActionClear;
                dep.storeAction = pass ? MTLStoreActionDontCare : MTLStoreActionStore;
                dep.clearDepth = 1;
            }
            auto c = d.colorAttachments[0];
            if (pass != 0) {
                c.texture = pass == 2 ? out : col;
                c.loadAction = MTLLoadActionClear;
                c.storeAction = MTLStoreActionStore;
                c.clearColor = MTLClearColorMake(.73, .831, .894, 920.);
            }
            auto enc = [buffer renderCommandEncoderWithDescriptor:d];
            [enc setRenderPipelineState:pass == 0 ? sm : pass == 1 ? fill : post];
            if (pass)
                [enc setFragmentTexture:pass == 2 ? col : shadow atIndex:0];
            if (pass)
                [enc setFragmentBytes:&u length:sizeof(Uni) atIndex:2];
            if (pass == 2)
                [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            else {
                [enc setDepthStencilState:zTest];
                [enc setVertexBuffer:verts offset:0 atIndex:0];
                [enc setVertexBuffer:models offset:0 atIndex:1];
                [enc setVertexBytes:&u length:sizeof(Uni) atIndex:2];
                if (!pass)
                    [enc setDepthBias:0.00003f slopeScale:.847f clamp:.00021f];
                base = 0;
                for (auto& g : groups) {
                    size_t n = g.copies.size();
                    auto& m = g.shape;
                    if (!n)
                        continue;
                    bool show = n > 1 || m.radius < 12.f ||
                                (pass ? cam.visible(m)
                                      : (simd_length(m.center - cam.center) <
                                         cam.shadowHalf * 1.62f + m.radius + 42.f));
                    if (show)
                        [enc drawPrimitives:MTLPrimitiveTypeTriangle
                                vertexStart:m.start
                                vertexCount:m.count
                              instanceCount:n
                               baseInstance:base];
                    base += n;
                }
            }
            [enc endEncoding];
        }
        auto blit = [buffer blitCommandEncoder];
        [blit copyFromTexture:out
                         sourceSlice:0
                         sourceLevel:0
                        sourceOrigin:MTLOriginMake(0, 0, 0)
                          sourceSize:MTLSizeMake(w, h, 1)
                            toBuffer:raw
                   destinationOffset:0
              destinationBytesPerRow:pitch
            destinationBytesPerImage:pitch * h];
        [blit endEncoding];
        [buffer commit];
        [buffer waitUntilCompleted];
        if (buffer.error) {
            NSLog(@"%@", buffer.error);
            exit(3);
        }
        for (int y = 0; y < h; y++)
            memcpy(dest + y * w * 4, (uint8_t*)raw.contents + pitch * y, w * 4);
    }
};
#include "movie.h"
int main(int argc, char** argv) {
    @autoreleasepool {
        loadSet();
        return play(argc, argv);
    }
}
