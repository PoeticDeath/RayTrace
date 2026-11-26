#include <stdio.h>
#include <math.h>
#include <stdlib.h>

/* ---------- tiny vector library ---------- */
typedef struct { double x, y, z; } Vec;

static Vec vec(double x, double y, double z) { return (Vec){x, y, z}; }
static Vec add(Vec a, Vec b) { return vec(a.x+b.x, a.y+b.y, a.z+b.z); }
static Vec sub(Vec a, Vec b) { return vec(a.x-b.x, a.y-b.y, a.z-b.z); }
static Vec mul(Vec a, double t) { return vec(a.x*t, a.y*t, a.z*t); }
static Vec vmul(Vec a, Vec b) { return vec(a.x*b.x, a.y*b.y, a.z*b.z); }
static Vec vdiv(Vec a, Vec b) { return vec(a.x/b.x, a.y/b.y, a.z/b.z); }
static double dot(Vec a, Vec b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static Vec norm(Vec a) { double l = sqrt(dot(a,a)); return mul(a, 1.0/l); }

/* ---------- scene ---------- */
typedef struct { Vec center, color; double radius; int metal; } Sphere;

static Sphere spheres[] = {
    { {0, -1000, 0},   {0.6, 0.6, 0.6}, 1000, 0 },   /* checkerboard floor */
    { {-2, 0.5, 1},    {0.2, 0.6, 0.9}, 1.0, 1 },     /* blue metal */
    { { 2, 0.2, 1},    {0.9, 0.3, 0.2}, 1.0, 0 },     /* red diffuse */
    { { 0, 1.2, 0.5},  {0.9, 0.8, 0.2}, 0.6, 1 },     /* gold metal */
};
#define NSPHERES (sizeof(spheres)/sizeof(spheres[0]))

static Vec light_dir;  /* sun, normalized in main() */

/* ---------- ray-sphere intersection ---------- */
static double hit_sphere(Vec ro, Vec rd, Sphere s) {
    Vec oc = sub(ro, s.center);
    double b = dot(oc, rd), c = dot(oc, oc) - s.radius*s.radius;
    double disc = b*b - c;
    if (disc < 0) return -1;
    double t = -b - sqrt(disc);
    return t > 1e-4 ? t : -1;
}

static int closest_hit(Vec ro, Vec rd, double *t_out, int *id_out) {
    double best = 1e30; int id = -1;
    for (int i = 0; i < NSPHERES; i++) {
        double t = hit_sphere(ro, rd, spheres[i]);
        if (t > 0 && t < best) { best = t; id = i; }
    }
    *t_out = best; *id_out = id;
    return id >= 0;
}

static int in_shadow(Vec p, int exclude) {
    for (int i = 0; i < NSPHERES; i++) {
        if (i == exclude) continue;
        if (hit_sphere(p, light_dir, spheres[i]) > 0) return 1;
    }
    return 0;
}

static Vec checker(Vec p) {
    int c = ((int)floor(p.x) + (int)floor(p.z)) & 1;
    return c ? vec(0.9, 0.9, 0.9) : vec(0.2, 0.2, 0.2);
}

/* ---------- sky ---------- */
static Vec sky(Vec rd) {
    double k = 0.5 * (rd.y + 1.0);
    Vec c = add(mul(vec(1,1,1), 1-k), mul(vec(0.5,0.7,1.0), k));
    double sun = fmax(dot(rd, light_dir), 0.0);
    return add(c, mul(vec(1,1,1), pow(sun, 400.0) * 2.0));  /* sun disc */
}

/* ---------- recursive trace with reflections ---------- */
static Vec trace(Vec ro, Vec rd, int depth) {
    double t; int id;
    if (!closest_hit(ro, rd, &t, &id)) return sky(rd);

    Vec p = add(ro, mul(rd, t));
    Vec n = norm(sub(p, spheres[id].center));
    Vec base = (id == 0) ? checker(p) : spheres[id].color;

    /* diffuse: ambient + Lambert, with shadow */
    double lambert = fmax(dot(n, light_dir), 0.0);
    double light = 0.15 + 0.85 * lambert;
    if (in_shadow(add(p, mul(n, 1e-4)), id)) light = 0.15;
    Vec col = mul(base, light);

    /* specular: Blinn-Phong highlight, tinted by surface color */
    Vec view = norm(mul(rd, -1));
    Vec half = norm(add(view, light_dir));
    double spec = pow(fmax(dot(n, half), 0.0), 120.0) * (spheres[id].metal ? 0.0 : 0.05);
    col = add(col, mul(base, spec));

    /* reflection: metal reflects fully, diffuse at grazing angles */
    if (depth < 4 && id != 0) {
        double f = spheres[id].metal ? 0.15 : 0.05;
        Vec refl_dir = norm(sub(rd, mul(n, 2.0 * dot(rd, n))));
        Vec refl = trace(add(p, mul(n, 1e-4)), refl_dir, depth + 1);
        col = add(col, mul(refl, f));
    }
    return col;
}

/* ---------- render with 4x4 supersampling ---------- */
int main(void) {
    const int W = 1920, H = 1200, SS = 4;
    light_dir = norm(vec(-0.6, 1.0, -0.4));

    Vec eye = vec(0, 1.5, 4.5);
    Vec look = norm(vec(0, 0.4, -1));
    Vec right = norm(vec(1, 0, 0));
    Vec up = norm(sub(vec(0,1,0), mul(right, dot(right, vec(0,1,0)))));

    printf("P6\n%d %d\n255\n", W, H);
    for (int j = 0; j < H; j++) {
        for (int i = 0; i < W; i++) {
            Vec acc = vec(0, 0, 0);
            for (int sy = 0; sy < SS; sy++) {
                for (int sx = 0; sx < SS; sx++) {
                    double u = (2.0*(i + (sx+0.5)/SS)/W - 1.0) * (W/(double)H) * 0.6;
                    double v = 1.0 - 2.0*(j + (sy+0.5)/SS)/H;
                    Vec rd = norm(add(add(mul(right, u), mul(up, v)), look));
                    Vec c = trace(eye, rd, 0);
                    acc = add(acc, c);
                }
            }
            acc = mul(acc, 1.0/(SS*SS));
            unsigned char px[3];
            for (int c = 0; c < 3; c++) {
                double v2 = c==0 ? acc.x : c==1 ? acc.y : acc.z;
                px[c] = (unsigned char)(255.0 * sqrt(v2));  /* gamma */
            }
            fwrite(px, 1, 3, stdout);
        }
    }
    return 0;
}
