// Update from https://github.com/texus/nanosvg
// Some modifications have been made to the original file:
// - All floats were replaced by doubles (to get rid of warnings about implicit conversions and promotions)
// - Some other c++ compiler warnings were fixed, mainly about usage of old-style casts

// - The parser was rewritten on top of a small in-place DOM: CSS <style> rules, <use>/<symbol>, nested <svg>,
//   clipPath, mask, embedded PNG <image>, gradient inheritance, and faster number/colour/path parsing
/*
 * Copyright (c) 2013-14 Mikko Mononen memon@inside.org
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 * The SVG parser is based on Anti-Grain Geometry 2.4 SVG example
 * Copyright (C) 2002-2004 Maxim Shemanarev (McSeem) (http://www.antigrain.com/)
 *
 * Arc calculation code based on canvg (https://code.google.com/p/canvg/)
 *
 * Bounding box calculation based on http://blog.hackers-cafe.net/2009/06/how-to-calculate-bezier-curves-bounding.html
 *
 */


#ifndef NANOSVG_H
#define NANOSVG_H

#include <stddef.h>

#ifndef NANOSVG_CPLUSPLUS
#ifdef __cplusplus
extern "C" {
#endif
#endif

// NanoSVG is a simple stupid single-header-file SVG parse. The output of the parser is a list of cubic bezier shapes.
//
// Supported: svg (also nested), g, a, switch, defs, symbol, use, path, rect, circle, ellipse, line, polyline, polygon,
// image (embedded base64 PNG), linearGradient, radialGradient, stop, clipPath, mask, style (type, .class and #id
// selectors), the common presentation properties and transforms.
// Not supported (ignored): text, filter, pattern, marker, animation, external references.
//
// The units passed to NanoSVG should be one of: 'px', 'pt', 'pc' 'mm', 'cm', or 'in'.
// DPI (dots-per-inch) controls how the unit conversion is done.
//
// If you don't know or care about the units stuff, "px" and 96 should get you going.

enum NSVGpaintType {
	NSVG_PAINT_UNDEF = -1,
	NSVG_PAINT_NONE = 0,
	NSVG_PAINT_COLOR = 1,
	NSVG_PAINT_LINEAR_GRADIENT = 2,
	NSVG_PAINT_RADIAL_GRADIENT = 3,
	NSVG_PAINT_IMAGE = 4
};

enum NSVGspreadType {
	NSVG_SPREAD_PAD = 0,
	NSVG_SPREAD_REFLECT = 1,
	NSVG_SPREAD_REPEAT = 2
};

enum NSVGlineJoin {
	NSVG_JOIN_MITER = 0,
	NSVG_JOIN_ROUND = 1,
	NSVG_JOIN_BEVEL = 2
};

enum NSVGlineCap {
	NSVG_CAP_BUTT = 0,
	NSVG_CAP_ROUND = 1,
	NSVG_CAP_SQUARE = 2
};

enum NSVGfillRule {
	NSVG_FILLRULE_NONZERO = 0,
	NSVG_FILLRULE_EVENODD = 1
};

enum NSVGflags {
	NSVG_FLAGS_VISIBLE = 0x01,
	NSVG_FLAGS_STROKE_FIRST = 0x02,	// paint-order: stroke
	NSVG_FLAGS_RECT = 0x04			// axis aligned rectangle with square corners
};

typedef struct NSVGgradientStop {
	unsigned int color;
	double offset;
} NSVGgradientStop;

typedef struct NSVGgradient {
	double xform[6];
	char spread;
	double fx, fy;
	int nstops;
	NSVGgradientStop stops[1];
} NSVGgradient;


typedef struct NSVGbitmap {
	unsigned char* data;		// The encoded (PNG) file.
	size_t size;
	double xform[6];			// Maps image coordinates to the unit square of the bitmap.
} NSVGbitmap;

typedef struct NSVGpaint {
	signed char type;
	union {
		unsigned int color;
		NSVGgradient* gradient;
		NSVGbitmap* bitmap;
	};
} NSVGpaint;

typedef struct NSVGpath
{
	double* pts;				// Cubic bezier points: x0,y0, [cpx1,cpx1,cpx2,cpy2,x1,y1], ...
	int npts;					// Total number of bezier points.
	char closed;				// Flag indicating if shapes should be treated as closed.
	double bounds[4];			// Tight bounding box of the shape [minx,miny,maxx,maxy].
	struct NSVGpath* next;		// Pointer to next path, or nullptr if last element.
} NSVGpath;


// A clipPath or mask instance. Shapes sharing one instance are adjacent in the shape list.
typedef struct NSVGclip {
	struct NSVGshape* shapes;	// Content of the clipPath/mask.
	struct NSVGclip* parent;	// Further clip which has to be intersected with this one, or nullptr.
	struct NSVGclip* next;		// Next clip owned by the image.
	char luminance;				// Set for masks: coverage is the luminance of the content, not only its alpha.
} NSVGclip;

typedef struct NSVGshape
{
	char id[64];				// Optional 'id' attr of the shape or its group
	NSVGpaint fill;				// Fill paint
	NSVGpaint stroke;			// Stroke paint
	double opacity;				// Opacity of the shape.
	double strokeWidth;			// Stroke width (scaled).
	double strokeDashOffset;	// Stroke dash offset (scaled).
	double strokeDashArray[8];	// Stroke dash array (scaled).
	char strokeDashCount;		// Number of dash values in dash array.
	char strokeLineJoin;		// Stroke join type.
	char strokeLineCap;			// Stroke cap type.
	double miterLimit;			// Miter limit
	char fillRule;				// Fill rule, see NSVGfillRule.
	unsigned char flags;		// Logical or of NSVG_FLAGS_* flags
	double bounds[4];			// Tight bounding box of the shape [minx,miny,maxx,maxy].
	NSVGclip* clip;				// Clip/mask chain, or nullptr.
	NSVGpath* paths;			// Linked list of paths in the image.
	struct NSVGshape* next;		// Pointer to next shape, or nullptr if last element.
} NSVGshape;

typedef struct NSVGimage
{
	double width;				// Width of the image.
	double height;				// Height of the image.
	NSVGshape* shapes;			// Linked list of shapes in the image.
	NSVGclip* clips;			// All clips referenced by shapes.
} NSVGimage;

// Parses SVG file from a file, returns SVG image as paths.
NSVGimage* nsvgParseFromFile(const char* filename, const char* units, double dpi);

// Parses SVG file from a null terminated string, returns SVG image as paths.
// Important note: changes the string.
NSVGimage* nsvgParse(char* input, const char* units, double dpi);

// Duplicates a path.
NSVGpath* nsvgDuplicatePath(NSVGpath* p);

// Deletes an image.
void nsvgDelete(NSVGimage* image);

#ifndef NANOSVG_CPLUSPLUS
#ifdef __cplusplus
}
#endif
#endif

#endif // NANOSVG_H

#ifdef NANOSVG_IMPLEMENTATION

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>
#include <utility>
#include <vector>

#define NSVG_PI (3.14159265358979323846264338327)
#define NSVG_KAPPA90 (0.5522847493)	// Length proportional to radius of a cubic bezier handle for 90deg arcs.

#define NSVG_ALIGN_MIN 0
#define NSVG_ALIGN_MID 1
#define NSVG_ALIGN_MAX 2
#define NSVG_ALIGN_NONE 0
#define NSVG_ALIGN_MEET 1
#define NSVG_ALIGN_SLICE 2

#define NSVG_NOTUSED(v) do { (void)(1 ? (void)0 : ( (void)(v) ) ); } while(0)
#define NSVG_RGB(r, g, b) ((static_cast<unsigned int>(r)) | (static_cast<unsigned int>(g) << 8) | (static_cast<unsigned int>(b) << 16))
#define NSVG_RGBA(r, g, b, a) ((static_cast<unsigned int>(r)) | (static_cast<unsigned int>(g) << 8) | (static_cast<unsigned int>(b) << 16) | (static_cast<unsigned int>(a) << 24))

#define NSVG_INLINE inline

#define NSVG_MAX_DASHES 8
#define NSVG_MAX_DEPTH 64			// nesting of rendered elements, including <use> expansion
#define NSVG_MAX_CLIP_DEPTH 4
#define NSVG_MAX_VISITS 50000		// bounds the work of recursive <use> constructs
#define NSVG_MAX_FILE (16 * 1024 * 1024)

static NSVG_INLINE int nsvg__isspace(char c)
{
	return c == ' ' || (c >= '\t' && c <= '\r');
}

static NSVG_INLINE int nsvg__isdigit(char c)
{
	return c >= '0' && c <= '9';
}

static NSVG_INLINE int nsvg__isalpha(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static NSVG_INLINE double nsvg__minf(double a, double b) { return a < b ? a : b; }
static NSVG_INLINE double nsvg__maxf(double a, double b) { return a > b ? a : b; }


enum NSVGunits {
	NSVG_UNITS_USER,
	NSVG_UNITS_PX,
	NSVG_UNITS_PT,
	NSVG_UNITS_PC,
	NSVG_UNITS_MM,
	NSVG_UNITS_CM,
	NSVG_UNITS_IN,
	NSVG_UNITS_PERCENT,
	NSVG_UNITS_EM,
	NSVG_UNITS_EX
};

typedef struct NSVGcoordinate {
	double value;
	int units;
} NSVGcoordinate;

enum NSVGtag {
	NSVG_TAG_GROUP,		// <g>, <a> and unknown elements
	NSVG_TAG_SVG,
	NSVG_TAG_SWITCH,
	NSVG_TAG_PATH,
	NSVG_TAG_RECT,
	NSVG_TAG_CIRCLE,
	NSVG_TAG_ELLIPSE,
	NSVG_TAG_LINE,
	NSVG_TAG_POLYLINE,
	NSVG_TAG_POLYGON,
	NSVG_TAG_USE,
	NSVG_TAG_IMAGE,
	// everything from here on is not rendered where it appears
	NSVG_TAG_SYMBOL,
	NSVG_TAG_CLIPPATH,
	NSVG_TAG_MASK,
	NSVG_TAG_LINEARGRADIENT,
	NSVG_TAG_RADIALGRADIENT,
	NSVG_TAG_STOP,
	NSVG_TAG_STYLE,
	NSVG_TAG_SKIP
};

typedef struct NSVGnode {
	int tag;
	int attr, nattr;	// range in NSVGparser::attrs (name/value pairs)
	int child, next;	// node indices, -1 if none
	const char* name;
} NSVGnode;

// Computed style of the element being rendered.
typedef struct NSVGattrib
{
	char id[64];
	double xform[6];
	unsigned int fillColor, strokeColor, color, stopColor;
	double fillAlpha, strokeAlpha, colorAlpha, stopAlpha;	// alpha carried by the colour value itself
	double opacity, fillOpacity, strokeOpacity, stopOpacity;
	char fillRef[64], strokeRef[64];
	double strokeWidth;
	double strokeDashOffset;
	double strokeDashArray[NSVG_MAX_DASHES];
	int strokeDashCount;
	char strokeLineJoin;
	char strokeLineCap;
	double miterLimit;
	char fillRule, clipRule;
	double fontSize;
	char hasFill, hasStroke;	// NSVG_HAS_*
	char fillFallback, strokeFallback;
	char visible, strokeFirst;
	// not inherited
	char display;
	double selfOpacity;
	double own[6];
	char hasOwn;
	char clipRef[64], maskRef[64];
} NSVGattrib;

enum { NSVG_HAS_NONE, NSVG_HAS_COLOR, NSVG_HAS_URL, NSVG_HAS_CURRENT };

typedef struct NSVGcssRule {
	const char* tag;
	const char* id;
	const char* cls[4];
	int ncls;
	int specificity;
	const char* decl;
} NSVGcssRule;

typedef struct NSVGgradientData
{
	int node;
	signed char type;
	char spread, units;
	unsigned int set;		// attributes given explicitly, see NSVG_GRAD_*
	NSVGcoordinate c[5];	// linear: x1,y1,x2,y2 - radial: cx,cy,r,fx,fy
	double xform[6];
	int stopStart, nstops;	// range in NSVGparser::stops
} NSVGgradientData;

enum { NSVG_GRAD_UNITS = 1 << 5, NSVG_GRAD_SPREAD = 1 << 6, NSVG_GRAD_XFORM = 1 << 7 };

typedef struct NSVGparser
{
	std::vector<NSVGnode> nodes;
	std::vector<const char*> attrs;
	std::vector<std::pair<const char*, int> > ids;
	std::vector<char> cssText;
	std::vector<NSVGcssRule> rules;
	std::vector<NSVGgradientData> gradients;
	std::vector<NSVGgradientStop> stops;

	NSVGattrib* attr;		// style of the element being rendered
	double* pts;
	int npts;
	int cpts;
	NSVGpath* plist;
	NSVGimage* image;
	NSVGshape* shapesTail;
	double viewMinx, viewMiny, viewWidth, viewHeight;	// root viewBox
	double vpMinx, vpMiny, vpWidth, vpHeight;			// current viewport, for percentages
	int alignX, alignY, alignType;
	double dpi;
	int depth, clipDepth, inClip, visits;
} NSVGparser;

static void nsvg__xformIdentity(double* t)
{
	t[0] = 1.0; t[1] = 0.0;
	t[2] = 0.0; t[3] = 1.0;
	t[4] = 0.0; t[5] = 0.0;
}

static void nsvg__xformSetTranslation(double* t, double tx, double ty)
{
	t[0] = 1.0; t[1] = 0.0;
	t[2] = 0.0; t[3] = 1.0;
	t[4] = tx; t[5] = ty;
}

static void nsvg__xformSetScale(double* t, double sx, double sy)
{
	t[0] = sx; t[1] = 0.0;
	t[2] = 0.0; t[3] = sy;
	t[4] = 0.0; t[5] = 0.0;
}

static void nsvg__xformSetSkewX(double* t, double a)
{
	t[0] = 1.0; t[1] = 0.0;
	t[2] = tan(a); t[3] = 1.0;
	t[4] = 0.0; t[5] = 0.0;
}

static void nsvg__xformSetSkewY(double* t, double a)
{
	t[0] = 1.0; t[1] = tan(a);
	t[2] = 0.0; t[3] = 1.0;
	t[4] = 0.0; t[5] = 0.0;
}

static void nsvg__xformSetRotation(double* t, double a)
{
	double cs = cos(a), sn = sin(a);
	t[0] = cs; t[1] = sn;
	t[2] = -sn; t[3] = cs;
	t[4] = 0.0; t[5] = 0.0;
}

static void nsvg__xformMultiply(double* t, double* s)
{
	double t0 = t[0] * s[0] + t[1] * s[2];
	double t2 = t[2] * s[0] + t[3] * s[2];
	double t4 = t[4] * s[0] + t[5] * s[2] + s[4];
	t[1] = t[0] * s[1] + t[1] * s[3];
	t[3] = t[2] * s[1] + t[3] * s[3];
	t[5] = t[4] * s[1] + t[5] * s[3] + s[5];
	t[0] = t0;
	t[2] = t2;
	t[4] = t4;
}


static void nsvg__xformInverse(double* inv, double* t)
{
	double invdet, det = t[0] * t[3] - t[2] * t[1];
	if (det > -1e-12 && det < 1e-12) {
		nsvg__xformIdentity(inv);
		return;
	}
	invdet = 1.0 / det;
	inv[0] = t[3] * invdet;
	inv[2] = -t[2] * invdet;
	inv[4] = (t[2] * t[5] - t[3] * t[4]) * invdet;
	inv[1] = -t[1] * invdet;
	inv[3] = t[0] * invdet;
	inv[5] = (t[1] * t[4] - t[0] * t[5]) * invdet;
}

static void nsvg__xformPremultiply(double* t, double* s)
{
	double s2[6];
	memcpy(s2, s, sizeof(double)*6);
	nsvg__xformMultiply(s2, t);
	memcpy(t, s2, sizeof(double)*6);
}

static void nsvg__xformPoint(double* dx, double* dy, double x, double y, double* t)
{
	*dx = x*t[0] + y*t[2] + t[4];
	*dy = x*t[1] + y*t[3] + t[5];
}

static void nsvg__xformVec(double* dx, double* dy, double x, double y, double* t)
{
	*dx = x*t[0] + y*t[2];
	*dy = x*t[1] + y*t[3];
}

#define NSVG_EPSILON (1e-12)

static int nsvg__ptInBounds(double* pt, double* bounds)
{
	return pt[0] >= bounds[0] && pt[0] <= bounds[2] && pt[1] >= bounds[1] && pt[1] <= bounds[3];
}


static double nsvg__evalBezier(double t, double p0, double p1, double p2, double p3)
{
	double it = 1.0-t;
	return it*it*it*p0 + 3.0*it*it*t*p1 + 3.0*it*t*t*p2 + t*t*t*p3;
}

static void nsvg__curveBounds(double* bounds, double* curve)
{
	int i, j;
	double roots[2], b2ac, t, v;
	double* v0 = &curve[0];
	double* v1 = &curve[2];
	double* v2 = &curve[4];
	double* v3 = &curve[6];

	// Start the bounding box by end points
	bounds[0] = nsvg__minf(v0[0], v3[0]);
	bounds[1] = nsvg__minf(v0[1], v3[1]);
	bounds[2] = nsvg__maxf(v0[0], v3[0]);
	bounds[3] = nsvg__maxf(v0[1], v3[1]);

	// Bezier curve fits inside the convex hull of it's control points.
	// If control points are inside the bounds, we're done.
	if (nsvg__ptInBounds(v1, bounds) && nsvg__ptInBounds(v2, bounds))
		return;

	// Add bezier curve inflection points in X and Y.
	for (i = 0; i < 2; i++) {
		double a, b, c;
		int count;
		a = -3.0 * v0[i] + 9.0 * v1[i] - 9.0 * v2[i] + 3.0 * v3[i];
		b = 6.0 * v0[i] - 12.0 * v1[i] + 6.0 * v2[i];
		c = 3.0 * v1[i] - 3.0 * v0[i];
		count = 0;
		if (fabs(a) < NSVG_EPSILON) {
			if (fabs(b) > NSVG_EPSILON) {
				t = -c / b;
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
			}
		} else {
			b2ac = b*b - 4.0*c*a;
			if (b2ac > NSVG_EPSILON) {
				t = (-b + sqrt(b2ac)) / (2.0 * a);
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
				t = (-b - sqrt(b2ac)) / (2.0 * a);
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
			}
		}
		for (j = 0; j < count; j++) {
			v = nsvg__evalBezier(roots[j], v0[i], v1[i], v2[i], v3[i]);
			bounds[0+i] = nsvg__minf(bounds[0+i], v);
			bounds[2+i] = nsvg__maxf(bounds[2+i], v);
		}
	}
}

static void nsvg__deletePaths(NSVGpath* path)
{
	while (path) {
		NSVGpath *next = path->next;
		free(path->pts);
		free(path);
		path = next;
	}
}

static void nsvg__deletePaint(NSVGpaint* paint)
{
	if (paint->type == NSVG_PAINT_LINEAR_GRADIENT || paint->type == NSVG_PAINT_RADIAL_GRADIENT)
		free(paint->gradient);
	else if (paint->type == NSVG_PAINT_IMAGE && paint->bitmap != nullptr) {
		free(paint->bitmap->data);
		free(paint->bitmap);
	}
}

static void nsvg__deleteShapes(NSVGshape* shape)
{
	while (shape != nullptr) {
		NSVGshape* next = shape->next;
		nsvg__deletePaths(shape->paths);
		nsvg__deletePaint(&shape->fill);
		nsvg__deletePaint(&shape->stroke);
		free(shape);
		shape = next;
	}
}

static void nsvg__resetPath(NSVGparser* p)
{
	p->npts = 0;
}

static void nsvg__addPoint(NSVGparser* p, double x, double y)
{
	if (p->npts+1 > p->cpts) {
		p->cpts = p->cpts ? p->cpts*2 : 8;
		p->pts = static_cast<double*>(realloc(p->pts, p->cpts*2*sizeof(double)));
		if (!p->pts) return;
	}
	p->pts[p->npts*2+0] = x;
	p->pts[p->npts*2+1] = y;
	p->npts++;
}

static void nsvg__moveTo(NSVGparser* p, double x, double y)
{
	if (p->npts > 0) {
		p->pts[(p->npts-1)*2+0] = x;
		p->pts[(p->npts-1)*2+1] = y;
	} else {
		nsvg__addPoint(p, x, y);
	}
}

static void nsvg__lineTo(NSVGparser* p, double x, double y)
{
	if (p->npts > 0) {
		double px, py, dx, dy;
		px = p->pts[(p->npts-1)*2+0];
		py = p->pts[(p->npts-1)*2+1];
		dx = x - px;
		dy = y - py;
		nsvg__addPoint(p, px + dx/3.0, py + dy/3.0);
		nsvg__addPoint(p, x - dx/3.0, y - dy/3.0);
		nsvg__addPoint(p, x, y);
	}
}

static void nsvg__cubicBezTo(NSVGparser* p, double cpx1, double cpy1, double cpx2, double cpy2, double x, double y)
{
	if (p->npts > 0) {
		nsvg__addPoint(p, cpx1, cpy1);
		nsvg__addPoint(p, cpx2, cpy2);
		nsvg__addPoint(p, x, y);
	}
}

static double nsvg__convertToPixels(NSVGparser* p, NSVGcoordinate c, double orig, double length)
{
	switch (c.units) {
		case NSVG_UNITS_PT:			return c.value / 72.0 * p->dpi;
		case NSVG_UNITS_PC:			return c.value / 6.0 * p->dpi;
		case NSVG_UNITS_MM:			return c.value / 25.4 * p->dpi;
		case NSVG_UNITS_CM:			return c.value / 2.54 * p->dpi;
		case NSVG_UNITS_IN:			return c.value * p->dpi;
		case NSVG_UNITS_EM:			return c.value * (p->attr ? p->attr->fontSize : 16.0);
		case NSVG_UNITS_EX:			return c.value * (p->attr ? p->attr->fontSize : 16.0) * 0.52; // x-height of Helvetica.
		case NSVG_UNITS_PERCENT:	return orig + c.value / 100.0 * length;
		default:					return c.value;
	}
}

static double nsvg__viewportDiagonal(NSVGparser* p)
{
	return sqrt(p->vpWidth*p->vpWidth + p->vpHeight*p->vpHeight) / sqrt(2.0);
}

static double nsvg__getAverageScale(double* t)
{
	double sx = sqrt(t[0]*t[0] + t[2]*t[2]);
	double sy = sqrt(t[1]*t[1] + t[3]*t[3]);
	return (sx + sy) * 0.5;
}

static void nsvg__getLocalBounds(double* bounds, NSVGshape *shape, double* xform)
{
	NSVGpath* path;
	double curve[4*2], curveBounds[4];
	int i, first = 1;
	for (path = shape->paths; path != nullptr; path = path->next) {
		nsvg__xformPoint(&curve[0], &curve[1], path->pts[0], path->pts[1], xform);
		for (i = 0; i < path->npts-1; i += 3) {
			nsvg__xformPoint(&curve[2], &curve[3], path->pts[(i+1)*2], path->pts[(i+1)*2+1], xform);
			nsvg__xformPoint(&curve[4], &curve[5], path->pts[(i+2)*2], path->pts[(i+2)*2+1], xform);
			nsvg__xformPoint(&curve[6], &curve[7], path->pts[(i+3)*2], path->pts[(i+3)*2+1], xform);
			nsvg__curveBounds(curveBounds, curve);
			if (first) {
				bounds[0] = curveBounds[0];
				bounds[1] = curveBounds[1];
				bounds[2] = curveBounds[2];
				bounds[3] = curveBounds[3];
				first = 0;
			} else {
				bounds[0] = nsvg__minf(bounds[0], curveBounds[0]);
				bounds[1] = nsvg__minf(bounds[1], curveBounds[1]);
				bounds[2] = nsvg__maxf(bounds[2], curveBounds[2]);
				bounds[3] = nsvg__maxf(bounds[3], curveBounds[3]);
			}
			curve[0] = curve[6];
			curve[1] = curve[7];
		}
	}
}

/* Numbers. We roll our own string to float because the std library one uses locale and messes things up. */

// Reads a number at *str, advancing it. Returns 0 (leaving *str untouched) if there is none.
static int nsvg__number(const char** str, double* out)
{
	static const double pow10[] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
	const char* s = *str;
	unsigned long long mant = 0;
	int digits = 0, exp = 0, any = 0, neg = 0;

	if (*s == '-' || *s == '+')
		neg = *s++ == '-';
	for (; nsvg__isdigit(*s); s++, any = 1) {
		if (digits < 18) {
			mant = mant * 10 + (*s - '0');
			if (mant) digits++;
		} else
			exp++;
	}
	if (*s == '.') {
		for (s++; nsvg__isdigit(*s); s++, any = 1) {
			if (digits < 18) {
				mant = mant * 10 + (*s - '0');
				if (mant) digits++;
				exp--;
			}
		}
	}
	if (!any)
		return 0;
	// exponent, but not the 'em' / 'ex' units
	if ((*s == 'e' || *s == 'E') && (nsvg__isdigit(s[1]) || ((s[1] == '-' || s[1] == '+') && nsvg__isdigit(s[2])))) {
		int e = 0, eneg = 0;
		s++;
		if (*s == '-' || *s == '+')
			eneg = *s++ == '-';
		for (; nsvg__isdigit(*s); s++)
			if (e < 1000) e = e * 10 + (*s - '0');
		exp += eneg ? -e : e;
	}

	double v = static_cast<double>(mant);
	if (exp < 0)
		v = exp >= -22 ? v / pow10[-exp] : v * pow(10.0, exp);
	else if (exp > 0)
		v = exp <= 22 ? v * pow10[exp] : v * pow(10.0, exp);
	*out = neg ? -v : v;
	*str = s;
	return 1;
}

static NSVG_INLINE const char* nsvg__skipSep(const char* s)
{
	while (nsvg__isspace(*s) || *s == ',') s++;
	return s;
}

static double nsvg__atof(const char* s)
{
	double v = 0.0;
	while (nsvg__isspace(*s)) s++;
	nsvg__number(&s, &v);
	return v;
}

static int nsvg__parseUnits(const char* units);

static NSVGcoordinate nsvg__coord(double v, int units)
{
	NSVGcoordinate coord = {v, units};
	return coord;
}

static NSVGcoordinate nsvg__parseCoordinateRaw(const char* str)
{
	NSVGcoordinate coord = {0, NSVG_UNITS_USER};
	while (nsvg__isspace(*str)) str++;
	nsvg__number(&str, &coord.value);
	coord.units = nsvg__parseUnits(str);
	return coord;
}

static double nsvg__parseCoordinate(NSVGparser* p, const char* str, double orig, double length)
{
	return nsvg__convertToPixels(p, nsvg__parseCoordinateRaw(str), orig, length);
}

/* Colours */

typedef struct NSVGNamedColor {
	const char* name;
	unsigned int color;
} NSVGNamedColor;

// sorted by name, looked up with a binary search
static const NSVGNamedColor nsvg__colors[] = {
	{ "aliceblue", NSVG_RGB(240, 248, 255) },
	{ "antiquewhite", NSVG_RGB(250, 235, 215) },
	{ "aqua", NSVG_RGB( 0, 255, 255) },
	{ "aquamarine", NSVG_RGB(127, 255, 212) },
	{ "azure", NSVG_RGB(240, 255, 255) },
	{ "beige", NSVG_RGB(245, 245, 220) },
	{ "bisque", NSVG_RGB(255, 228, 196) },
	{ "black", NSVG_RGB( 0, 0, 0) },
	{ "blanchedalmond", NSVG_RGB(255, 235, 205) },
	{ "blue", NSVG_RGB( 0, 0, 255) },
	{ "blueviolet", NSVG_RGB(138, 43, 226) },
	{ "brown", NSVG_RGB(165, 42, 42) },
	{ "burlywood", NSVG_RGB(222, 184, 135) },
	{ "cadetblue", NSVG_RGB( 95, 158, 160) },
	{ "chartreuse", NSVG_RGB(127, 255, 0) },
	{ "chocolate", NSVG_RGB(210, 105, 30) },
	{ "coral", NSVG_RGB(255, 127, 80) },
	{ "cornflowerblue", NSVG_RGB(100, 149, 237) },
	{ "cornsilk", NSVG_RGB(255, 248, 220) },
	{ "crimson", NSVG_RGB(220, 20, 60) },
	{ "cyan", NSVG_RGB( 0, 255, 255) },
	{ "darkblue", NSVG_RGB( 0, 0, 139) },
	{ "darkcyan", NSVG_RGB( 0, 139, 139) },
	{ "darkgoldenrod", NSVG_RGB(184, 134, 11) },
	{ "darkgray", NSVG_RGB(169, 169, 169) },
	{ "darkgreen", NSVG_RGB( 0, 100, 0) },
	{ "darkgrey", NSVG_RGB(169, 169, 169) },
	{ "darkkhaki", NSVG_RGB(189, 183, 107) },
	{ "darkmagenta", NSVG_RGB(139, 0, 139) },
	{ "darkolivegreen", NSVG_RGB( 85, 107, 47) },
	{ "darkorange", NSVG_RGB(255, 140, 0) },
	{ "darkorchid", NSVG_RGB(153, 50, 204) },
	{ "darkred", NSVG_RGB(139, 0, 0) },
	{ "darksalmon", NSVG_RGB(233, 150, 122) },
	{ "darkseagreen", NSVG_RGB(143, 188, 143) },
	{ "darkslateblue", NSVG_RGB( 72, 61, 139) },
	{ "darkslategray", NSVG_RGB( 47, 79, 79) },
	{ "darkslategrey", NSVG_RGB( 47, 79, 79) },
	{ "darkturquoise", NSVG_RGB( 0, 206, 209) },
	{ "darkviolet", NSVG_RGB(148, 0, 211) },
	{ "deeppink", NSVG_RGB(255, 20, 147) },
	{ "deepskyblue", NSVG_RGB( 0, 191, 255) },
	{ "dimgray", NSVG_RGB(105, 105, 105) },
	{ "dimgrey", NSVG_RGB(105, 105, 105) },
	{ "dodgerblue", NSVG_RGB( 30, 144, 255) },
	{ "firebrick", NSVG_RGB(178, 34, 34) },
	{ "floralwhite", NSVG_RGB(255, 250, 240) },
	{ "forestgreen", NSVG_RGB( 34, 139, 34) },
	{ "fuchsia", NSVG_RGB(255, 0, 255) },
	{ "gainsboro", NSVG_RGB(220, 220, 220) },
	{ "ghostwhite", NSVG_RGB(248, 248, 255) },
	{ "gold", NSVG_RGB(255, 215, 0) },
	{ "goldenrod", NSVG_RGB(218, 165, 32) },
	{ "gray", NSVG_RGB(128, 128, 128) },
	{ "green", NSVG_RGB( 0, 128, 0) },
	{ "greenyellow", NSVG_RGB(173, 255, 47) },
	{ "grey", NSVG_RGB(128, 128, 128) },
	{ "honeydew", NSVG_RGB(240, 255, 240) },
	{ "hotpink", NSVG_RGB(255, 105, 180) },
	{ "indianred", NSVG_RGB(205, 92, 92) },
	{ "indigo", NSVG_RGB( 75, 0, 130) },
	{ "ivory", NSVG_RGB(255, 255, 240) },
	{ "khaki", NSVG_RGB(240, 230, 140) },
	{ "lavender", NSVG_RGB(230, 230, 250) },
	{ "lavenderblush", NSVG_RGB(255, 240, 245) },
	{ "lawngreen", NSVG_RGB(124, 252, 0) },
	{ "lemonchiffon", NSVG_RGB(255, 250, 205) },
	{ "lightblue", NSVG_RGB(173, 216, 230) },
	{ "lightcoral", NSVG_RGB(240, 128, 128) },
	{ "lightcyan", NSVG_RGB(224, 255, 255) },
	{ "lightgoldenrodyellow", NSVG_RGB(250, 250, 210) },
	{ "lightgray", NSVG_RGB(211, 211, 211) },
	{ "lightgreen", NSVG_RGB(144, 238, 144) },
	{ "lightgrey", NSVG_RGB(211, 211, 211) },
	{ "lightpink", NSVG_RGB(255, 182, 193) },
	{ "lightsalmon", NSVG_RGB(255, 160, 122) },
	{ "lightseagreen", NSVG_RGB( 32, 178, 170) },
	{ "lightskyblue", NSVG_RGB(135, 206, 250) },
	{ "lightslategray", NSVG_RGB(119, 136, 153) },
	{ "lightslategrey", NSVG_RGB(119, 136, 153) },
	{ "lightsteelblue", NSVG_RGB(176, 196, 222) },
	{ "lightyellow", NSVG_RGB(255, 255, 224) },
	{ "lime", NSVG_RGB( 0, 255, 0) },
	{ "limegreen", NSVG_RGB( 50, 205, 50) },
	{ "linen", NSVG_RGB(250, 240, 230) },
	{ "magenta", NSVG_RGB(255, 0, 255) },
	{ "maroon", NSVG_RGB(128, 0, 0) },
	{ "mediumaquamarine", NSVG_RGB(102, 205, 170) },
	{ "mediumblue", NSVG_RGB( 0, 0, 205) },
	{ "mediumorchid", NSVG_RGB(186, 85, 211) },
	{ "mediumpurple", NSVG_RGB(147, 112, 219) },
	{ "mediumseagreen", NSVG_RGB( 60, 179, 113) },
	{ "mediumslateblue", NSVG_RGB(123, 104, 238) },
	{ "mediumspringgreen", NSVG_RGB( 0, 250, 154) },
	{ "mediumturquoise", NSVG_RGB( 72, 209, 204) },
	{ "mediumvioletred", NSVG_RGB(199, 21, 133) },
	{ "midnightblue", NSVG_RGB( 25, 25, 112) },
	{ "mintcream", NSVG_RGB(245, 255, 250) },
	{ "mistyrose", NSVG_RGB(255, 228, 225) },
	{ "moccasin", NSVG_RGB(255, 228, 181) },
	{ "navajowhite", NSVG_RGB(255, 222, 173) },
	{ "navy", NSVG_RGB( 0, 0, 128) },
	{ "oldlace", NSVG_RGB(253, 245, 230) },
	{ "olive", NSVG_RGB(128, 128, 0) },
	{ "olivedrab", NSVG_RGB(107, 142, 35) },
	{ "orange", NSVG_RGB(255, 165, 0) },
	{ "orangered", NSVG_RGB(255, 69, 0) },
	{ "orchid", NSVG_RGB(218, 112, 214) },
	{ "palegoldenrod", NSVG_RGB(238, 232, 170) },
	{ "palegreen", NSVG_RGB(152, 251, 152) },
	{ "paleturquoise", NSVG_RGB(175, 238, 238) },
	{ "palevioletred", NSVG_RGB(219, 112, 147) },
	{ "papayawhip", NSVG_RGB(255, 239, 213) },
	{ "peachpuff", NSVG_RGB(255, 218, 185) },
	{ "peru", NSVG_RGB(205, 133, 63) },
	{ "pink", NSVG_RGB(255, 192, 203) },
	{ "plum", NSVG_RGB(221, 160, 221) },
	{ "powderblue", NSVG_RGB(176, 224, 230) },
	{ "purple", NSVG_RGB(128, 0, 128) },
	{ "red", NSVG_RGB(255, 0, 0) },
	{ "rosybrown", NSVG_RGB(188, 143, 143) },
	{ "royalblue", NSVG_RGB( 65, 105, 225) },
	{ "saddlebrown", NSVG_RGB(139, 69, 19) },
	{ "salmon", NSVG_RGB(250, 128, 114) },
	{ "sandybrown", NSVG_RGB(244, 164, 96) },
	{ "seagreen", NSVG_RGB( 46, 139, 87) },
	{ "seashell", NSVG_RGB(255, 245, 238) },
	{ "sienna", NSVG_RGB(160, 82, 45) },
	{ "silver", NSVG_RGB(192, 192, 192) },
	{ "skyblue", NSVG_RGB(135, 206, 235) },
	{ "slateblue", NSVG_RGB(106, 90, 205) },
	{ "slategray", NSVG_RGB(112, 128, 144) },
	{ "slategrey", NSVG_RGB(112, 128, 144) },
	{ "snow", NSVG_RGB(255, 250, 250) },
	{ "springgreen", NSVG_RGB( 0, 255, 127) },
	{ "steelblue", NSVG_RGB( 70, 130, 180) },
	{ "tan", NSVG_RGB(210, 180, 140) },
	{ "teal", NSVG_RGB( 0, 128, 128) },
	{ "thistle", NSVG_RGB(216, 191, 216) },
	{ "tomato", NSVG_RGB(255, 99, 71) },
	{ "turquoise", NSVG_RGB( 64, 224, 208) },
	{ "violet", NSVG_RGB(238, 130, 238) },
	{ "wheat", NSVG_RGB(245, 222, 179) },
	{ "white", NSVG_RGB(255, 255, 255) },
	{ "whitesmoke", NSVG_RGB(245, 245, 245) },
	{ "yellow", NSVG_RGB(255, 255, 0) },
	{ "yellowgreen", NSVG_RGB(154, 205, 50) },
};

static int nsvg__hexval(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

static double nsvg__clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }

static double nsvg__hue(double m1, double m2, double h)
{
	if (h < 0) h += 1;
	if (h > 1) h -= 1;
	if (h * 6 < 1) return m1 + (m2 - m1) * h * 6;
	if (h * 2 < 1) return m2;
	if (h * 3 < 2) return m1 + (m2 - m1) * (2.0/3.0 - h) * 6;
	return m1;
}

// Parses any colour value into 0x00BBGGRR plus alpha. Returns 0 if the value is not a colour.
static int nsvg__parseColor(const char* str, unsigned int* rgb, double* alpha)
{
	while (nsvg__isspace(*str)) ++str;
	*alpha = 1.0;

	if (*str == '#') {
		int d[8], n = 0, v;
		for (str++; n < 8 && (v = nsvg__hexval(*str)) >= 0; str++)
			d[n++] = v;
		if (n == 3 || n == 4) {
			*rgb = NSVG_RGB(d[0]*17, d[1]*17, d[2]*17);
			if (n == 4) *alpha = d[3] / 15.0;
			return 1;
		}
		if (n == 6 || n == 8) {
			*rgb = NSVG_RGB(d[0]*16+d[1], d[2]*16+d[3], d[4]*16+d[5]);
			if (n == 8) *alpha = (d[6]*16+d[7]) / 255.0;
			return 1;
		}
		return 0;
	}

	const int isRGB = strncmp(str, "rgb", 3) == 0;
	if (isRGB || strncmp(str, "hsl", 3) == 0) {
		double v[4] = {0, 0, 0, 1};
		int pct[4] = {0, 0, 0, 0}, n;
		str = strchr(str, '(');
		if (str == nullptr) return 0;
		str++;
		for (n = 0; n < 4; n++) {
			while (nsvg__isspace(*str) || *str == ',' || *str == '/') str++;
			if (!nsvg__number(&str, &v[n])) break;
			if (*str == '%') { pct[n] = 1; str++; }
			else while (nsvg__isalpha(*str)) str++;	// "deg"
		}
		if (n < 3) return 0;
		if (n == 4) *alpha = nsvg__clamp01(pct[3] ? v[3] / 100.0 : v[3]);
		double c[3];
		if (isRGB) {
			for (int i = 0; i < 3; i++)
				c[i] = nsvg__clamp01(pct[i] ? v[i] / 100.0 : v[i] / 255.0);
		} else {
			const double h = v[0] / 360.0 - floor(v[0] / 360.0);
			const double s = nsvg__clamp01(v[1] / 100.0), l = nsvg__clamp01(v[2] / 100.0);
			const double m2 = l <= 0.5 ? l * (s + 1) : l + s - l * s, m1 = l * 2 - m2;
			c[0] = nsvg__hue(m1, m2, h + 1.0/3.0);
			c[1] = nsvg__hue(m1, m2, h);
			c[2] = nsvg__hue(m1, m2, h - 1.0/3.0);
		}
		*rgb = NSVG_RGB(c[0]*255 + 0.5, c[1]*255 + 0.5, c[2]*255 + 0.5);
		return 1;
	}

	char name[24];
	int n = 0;
	while (n < 23 && nsvg__isalpha(str[n])) {
		name[n] = static_cast<char>(str[n] | 0x20);
		n++;
	}
	name[n] = '\0';
	if (strcmp(name, "transparent") == 0) {
		*rgb = 0;
		*alpha = 0;
		return 1;
	}
	int lo = 0, hi = static_cast<int>(sizeof(nsvg__colors) / sizeof(NSVGNamedColor)) - 1;
	while (lo <= hi) {
		const int mid = (lo + hi) / 2;
		const int cmp = strcmp(name, nsvg__colors[mid].name);
		if (cmp == 0) {
			*rgb = nsvg__colors[mid].color;
			return 1;
		}
		if (cmp < 0) hi = mid - 1;
		else lo = mid + 1;
	}
	return 0;
}

static double nsvg__parseOpacity(const char* str)
{
	double val = 0.0;
	while (nsvg__isspace(*str)) str++;
	if (!nsvg__number(&str, &val)) return 1.0;
	if (*str == '%') val /= 100.0;
	return nsvg__clamp01(val);
}

static int nsvg__parseUnits(const char* units)
{
	if (units[0] == 'p' && units[1] == 'x')
		return NSVG_UNITS_PX;
	else if (units[0] == 'p' && units[1] == 't')
		return NSVG_UNITS_PT;
	else if (units[0] == 'p' && units[1] == 'c')
		return NSVG_UNITS_PC;
	else if (units[0] == 'm' && units[1] == 'm')
		return NSVG_UNITS_MM;
	else if (units[0] == 'c' && units[1] == 'm')
		return NSVG_UNITS_CM;
	else if (units[0] == 'i' && units[1] == 'n')
		return NSVG_UNITS_IN;
	else if (units[0] == '%')
		return NSVG_UNITS_PERCENT;
	else if (units[0] == 'e' && units[1] == 'm')
		return NSVG_UNITS_EM;
	else if (units[0] == 'e' && units[1] == 'x')
		return NSVG_UNITS_EX;
	return NSVG_UNITS_USER;
}

/* Transforms */

static void nsvg__parseTransform(double* xform, const char* str)
{
	nsvg__xformIdentity(xform);
	while (*str) {
		while (*str && !nsvg__isalpha(*str)) str++;
		const char* name = str;
		while (nsvg__isalpha(*str)) str++;
		const int len = static_cast<int>(str - name);
		while (nsvg__isspace(*str)) str++;
		if (*str != '(') {
			if (len == 0) break;
			continue;
		}
		str++;
		double a[6];
		int na = 0;
		while (na < 6) {
			str = nsvg__skipSep(str);
			if (!nsvg__number(&str, &a[na])) break;
			while (nsvg__isalpha(*str)) str++;	// CSS units
			na++;
		}
		while (*str && *str != ')') str++;
		if (*str) str++;
		if (na == 0) continue;

		double t[6];
		if (len == 6 && strncmp(name, "matrix", 6) == 0) {
			if (na != 6) continue;
			memcpy(t, a, sizeof(t));
		} else if (len == 9 && strncmp(name, "translate", 9) == 0) {
			nsvg__xformSetTranslation(t, a[0], na > 1 ? a[1] : 0.0);
		} else if (len == 5 && strncmp(name, "scale", 5) == 0) {
			nsvg__xformSetScale(t, a[0], na > 1 ? a[1] : a[0]);
		} else if (len == 6 && strncmp(name, "rotate", 6) == 0) {
			nsvg__xformSetRotation(t, a[0]/180.0*NSVG_PI);
			if (na > 2) {
				t[4] = a[1] - (a[1]*t[0] + a[2]*t[2]);
				t[5] = a[2] - (a[1]*t[1] + a[2]*t[3]);
			}
		} else if (len == 5 && strncmp(name, "skewX", 5) == 0) {
			nsvg__xformSetSkewX(t, a[0]/180.0*NSVG_PI);
		} else if (len == 5 && strncmp(name, "skewY", 5) == 0) {
			nsvg__xformSetSkewY(t, a[0]/180.0*NSVG_PI);
		} else
			continue;
		nsvg__xformPremultiply(xform, t);
	}
}

/* Style properties */

// Extracts the id of "url(#id)" (optionally quoted) and returns the text following it.
static const char* nsvg__parseUrl(char* id, const char* str)
{
	int i = 0;
	str += 4; // "url("
	while (nsvg__isspace(*str) || *str == '\'' || *str == '"') str++;
	if (*str == '#') str++;
	while (*str && *str != ')' && *str != '\'' && *str != '"') {
		if (i < 63) id[i++] = *str;
		str++;
	}
	id[i] = '\0';
	while (*str && *str != ')') str++;
	if (*str) str++;
	return str;
}

static void nsvg__parsePaint(const char* value, char* has, unsigned int* color, double* alpha, char* ref, char* fallback)
{
	while (nsvg__isspace(*value)) value++;
	if (strncmp(value, "none", 4) == 0) {
		*has = NSVG_HAS_NONE;
	} else if (strncmp(value, "url(", 4) == 0) {
		value = nsvg__parseUrl(ref, value);
		*has = NSVG_HAS_URL;
		*fallback = static_cast<char>(nsvg__parseColor(value, color, alpha));
	} else if (strncmp(value, "currentColor", 12) == 0) {
		*has = NSVG_HAS_CURRENT;
	} else {
		unsigned int c;
		double a;
		if (nsvg__parseColor(value, &c, &a)) {	// "inherit" and invalid values keep the inherited paint
			*has = NSVG_HAS_COLOR;
			*color = c;
			*alpha = a;
		}
	}
}

static int nsvg__parseStrokeDashArray(NSVGparser* p, const char* str, double* strokeDashArray)
{
	int count = 0, i;
	double sum = 0.0;

	while (count < NSVG_MAX_DASHES) {
		NSVGcoordinate c;
		str = nsvg__skipSep(str);
		if (!nsvg__number(&str, &c.value)) break;	// also handles "none"
		c.units = nsvg__parseUnits(str);
		while (nsvg__isalpha(*str) || *str == '%') str++;
		strokeDashArray[count++] = fabs(nsvg__convertToPixels(p, c, 0.0, nsvg__viewportDiagonal(p)));
	}

	for (i = 0; i < count; i++)
		sum += strokeDashArray[i];
	if (sum <= 1e-6)
		count = 0;

	return count;
}

static int nsvg__isProperty(const char* name)
{
	switch (name[0]) {
		case 'c': return strncmp(name, "color", 6) == 0 || strncmp(name, "clip-", 5) == 0;
		case 'd': return strcmp(name, "display") == 0;
		case 'f': return strncmp(name, "fill", 4) == 0 || strcmp(name, "font-size") == 0;
		case 'm': return strcmp(name, "mask") == 0;
		case 'o': return strcmp(name, "opacity") == 0;
		case 'p': return strcmp(name, "paint-order") == 0;
		case 's': return strncmp(name, "stroke", 6) == 0 || strncmp(name, "stop-", 5) == 0;
		case 't': return strcmp(name, "transform") == 0;
		case 'v': return strcmp(name, "visibility") == 0;
	}
	return 0;
}

static void nsvg__applyProperty(NSVGparser* p, const char* name, const char* value)
{
	NSVGattrib* attr = p->attr;

	if (strcmp(name, "fill") == 0) {
		nsvg__parsePaint(value, &attr->hasFill, &attr->fillColor, &attr->fillAlpha, attr->fillRef, &attr->fillFallback);
	} else if (strcmp(name, "stroke") == 0) {
		nsvg__parsePaint(value, &attr->hasStroke, &attr->strokeColor, &attr->strokeAlpha, attr->strokeRef, &attr->strokeFallback);
	} else if (strcmp(name, "stroke-width") == 0) {
		attr->strokeWidth = nsvg__parseCoordinate(p, value, 0.0, nsvg__viewportDiagonal(p));
	} else if (strcmp(name, "transform") == 0) {
		nsvg__parseTransform(attr->own, value);
		attr->hasOwn = 1;
	} else if (strcmp(name, "opacity") == 0) {
		attr->selfOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "fill-opacity") == 0) {
		attr->fillOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "stroke-opacity") == 0) {
		attr->strokeOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "fill-rule") == 0) {
		attr->fillRule = strncmp(value, "evenodd", 7) == 0 ? NSVG_FILLRULE_EVENODD : NSVG_FILLRULE_NONZERO;
	} else if (strcmp(name, "clip-rule") == 0) {
		attr->clipRule = strncmp(value, "evenodd", 7) == 0 ? NSVG_FILLRULE_EVENODD : NSVG_FILLRULE_NONZERO;
	} else if (strcmp(name, "stroke-linecap") == 0) {
		attr->strokeLineCap = value[0] == 'r' ? NSVG_CAP_ROUND : (value[0] == 's' ? NSVG_CAP_SQUARE : NSVG_CAP_BUTT);
	} else if (strcmp(name, "stroke-linejoin") == 0) {
		attr->strokeLineJoin = value[0] == 'r' ? NSVG_JOIN_ROUND : (value[0] == 'b' ? NSVG_JOIN_BEVEL : NSVG_JOIN_MITER);
	} else if (strcmp(name, "stroke-miterlimit") == 0) {
		attr->miterLimit = nsvg__maxf(0.0, nsvg__atof(value));
	} else if (strcmp(name, "stroke-dasharray") == 0) {
		attr->strokeDashCount = nsvg__parseStrokeDashArray(p, value, attr->strokeDashArray);
	} else if (strcmp(name, "stroke-dashoffset") == 0) {
		attr->strokeDashOffset = nsvg__parseCoordinate(p, value, 0.0, nsvg__viewportDiagonal(p));
	} else if (strcmp(name, "display") == 0) {
		attr->display = strncmp(value, "none", 4) != 0;
	} else if (strcmp(name, "visibility") == 0) {
		if (strncmp(value, "inherit", 7) != 0)
			attr->visible = strncmp(value, "visible", 7) == 0;
	} else if (strcmp(name, "clip-path") == 0) {
		if (strncmp(value, "url(", 4) == 0) nsvg__parseUrl(attr->clipRef, value);
		else attr->clipRef[0] = '\0';
	} else if (strcmp(name, "mask") == 0) {
		if (strncmp(value, "url(", 4) == 0) nsvg__parseUrl(attr->maskRef, value);
		else attr->maskRef[0] = '\0';
	} else if (strcmp(name, "color") == 0) {
		unsigned int c;
		double a;
		if (nsvg__parseColor(value, &c, &a)) {
			attr->color = c;
			attr->colorAlpha = a;
		}
	} else if (strcmp(name, "stop-color") == 0) {
		if (strncmp(value, "currentColor", 12) == 0) {
			attr->stopColor = attr->color;
			attr->stopAlpha = attr->colorAlpha;
		} else
			nsvg__parseColor(value, &attr->stopColor, &attr->stopAlpha);
	} else if (strcmp(name, "stop-opacity") == 0) {
		attr->stopOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "paint-order") == 0) {
		const char* s = strstr(value, "stroke");
		const char* f = strstr(value, "fill");
		attr->strokeFirst = s != nullptr && (f == nullptr || s < f);
	} else if (strcmp(name, "font-size") == 0) {
		attr->fontSize = nsvg__parseCoordinate(p, value, 0.0, attr->fontSize);
	}
}

// "name: value; name: value"
static void nsvg__parseStyle(NSVGparser* p, const char* str)
{
	char name[32];
	char value[512];

	while (*str) {
		while (nsvg__isspace(*str) || *str == ';') ++str;
		const char* start = str;
		while (*str && *str != ':' && *str != ';') ++str;
		if (*str != ':') continue;
		const char* end = str;
		while (end > start && nsvg__isspace(end[-1])) --end;
		size_t n = static_cast<size_t>(end - start);
		if (n >= sizeof(name)) n = sizeof(name) - 1;
		memcpy(name, start, n);
		name[n] = '\0';

		for (++str; nsvg__isspace(*str); ++str) {}
		start = str;
		while (*str && *str != ';' && *str != '!') ++str;	// '!' strips "!important"
		end = str;
		while (*str && *str != ';') ++str;
		while (end > start && nsvg__isspace(end[-1])) --end;
		n = static_cast<size_t>(end - start);
		if (n >= sizeof(value)) n = sizeof(value) - 1;
		memcpy(value, start, n);
		value[n] = '\0';

		if (n)
			nsvg__applyProperty(p, name, value);
	}
}

/* DOM */

static const char* nsvg__findAttr(NSVGparser* p, int node, const char* name)
{
	const NSVGnode& n = p->nodes[node];
	for (int i = n.attr; i < n.attr + n.nattr * 2; i += 2)
		if (strcmp(p->attrs[i], name) == 0)
			return p->attrs[i + 1];
	return nullptr;
}

static const char* nsvg__findHref(NSVGparser* p, int node)
{
	const char* href = nsvg__findAttr(p, node, "href");
	return href != nullptr ? href : nsvg__findAttr(p, node, "xlink:href");
}

static bool nsvg__idLess(const std::pair<const char*, int>& a, const std::pair<const char*, int>& b)
{
	return strcmp(a.first, b.first) < 0;
}

static int nsvg__findId(NSVGparser* p, const char* id)
{
	if (id == nullptr || *id == '\0')
		return -1;
	std::vector<std::pair<const char*, int> >::const_iterator it =
		std::lower_bound(p->ids.begin(), p->ids.end(), std::make_pair(id, 0), nsvg__idLess);
	return (it != p->ids.end() && strcmp(it->first, id) == 0) ? it->second : -1;
}

static int nsvg__tagId(const char* name)
{
	static const struct { const char* name; int tag; } tags[] = {	// sorted
		{ "circle", NSVG_TAG_CIRCLE }, { "clipPath", NSVG_TAG_CLIPPATH }, { "defs", NSVG_TAG_SKIP },
		{ "desc", NSVG_TAG_SKIP }, { "ellipse", NSVG_TAG_ELLIPSE }, { "filter", NSVG_TAG_SKIP },
		{ "flowRoot", NSVG_TAG_SKIP }, { "foreignObject", NSVG_TAG_SKIP }, { "image", NSVG_TAG_IMAGE },
		{ "line", NSVG_TAG_LINE }, { "linearGradient", NSVG_TAG_LINEARGRADIENT }, { "marker", NSVG_TAG_SKIP },
		{ "mask", NSVG_TAG_MASK }, { "metadata", NSVG_TAG_SKIP }, { "path", NSVG_TAG_PATH },
		{ "pattern", NSVG_TAG_SKIP }, { "polygon", NSVG_TAG_POLYGON }, { "polyline", NSVG_TAG_POLYLINE },
		{ "radialGradient", NSVG_TAG_RADIALGRADIENT }, { "rect", NSVG_TAG_RECT }, { "script", NSVG_TAG_SKIP },
		{ "stop", NSVG_TAG_STOP }, { "style", NSVG_TAG_STYLE }, { "svg", NSVG_TAG_SVG },
		{ "switch", NSVG_TAG_SWITCH }, { "symbol", NSVG_TAG_SYMBOL }, { "text", NSVG_TAG_SKIP },
		{ "title", NSVG_TAG_SKIP }, { "use", NSVG_TAG_USE }
	};
	int lo = 0, hi = static_cast<int>(sizeof(tags) / sizeof(tags[0])) - 1;
	while (lo <= hi) {
		const int mid = (lo + hi) / 2;
		const int cmp = strcmp(name, tags[mid].name);
		if (cmp == 0) return tags[mid].tag;
		if (cmp < 0) hi = mid - 1;
		else lo = mid + 1;
	}
	// elements of foreign namespaces are editor metadata
	return strchr(name, ':') != nullptr ? NSVG_TAG_SKIP : NSVG_TAG_GROUP;
}

// Decodes XML character references in place.
static void nsvg__decodeEntities(char* s)
{
	char* d = strchr(s, '&');
	if (d == nullptr) return;
	for (s = d; *s; ) {
		if (*s == '&') {
			static const struct { const char* name; int len; char c; } ent[] = {
				{ "&amp;", 5, '&' }, { "&lt;", 4, '<' }, { "&gt;", 4, '>' }, { "&quot;", 6, '"' }, { "&apos;", 6, '\'' } };
			int i;
			for (i = 0; i < 5; i++)
				if (strncmp(s, ent[i].name, ent[i].len) == 0) break;
			if (i < 5) {
				*d++ = ent[i].c;
				s += ent[i].len;
				continue;
			}
			if (s[1] == '#') {
				char* end = nullptr;
				const long v = s[2] == 'x' ? strtol(s + 3, &end, 16) : strtol(s + 2, &end, 10);
				if (end != nullptr && *end == ';' && v > 0 && v < 128) {
					*d++ = static_cast<char>(v);
					s = end + 1;
					continue;
				}
			}
		}
		*d++ = *s++;
	}
	*d = '\0';
}

static char* nsvg__skipPast(char* s, const char* token)
{
	char* e = strstr(s, token);
	return e != nullptr ? e + strlen(token) : s + strlen(s);
}

// Builds the node tree, null terminating names and values inside 'input'.
static void nsvg__parseXML(NSVGparser* p, char* s)
{
	struct Open { int node, lastChild; };
	std::vector<Open> stack;
	Open root = { -1, -1 };
	stack.push_back(root);
	p->nodes.reserve(256);
	p->attrs.reserve(1024);

	while (*s) {
		const bool inStyle = stack.back().node >= 0 && p->nodes[stack.back().node].tag == NSVG_TAG_STYLE;
		if (*s != '<') {
			char* e = strchr(s, '<');
			if (e == nullptr) e = s + strlen(s);
			if (inStyle) p->cssText.insert(p->cssText.end(), s, e);
			s = e;
		} else if (strncmp(s, "<!--", 4) == 0) {
			s = nsvg__skipPast(s + 4, "-->");
		} else if (strncmp(s, "<![CDATA[", 9) == 0) {
			char* b = s + 9;
			s = nsvg__skipPast(b, "]]>");
			if (inStyle) p->cssText.insert(p->cssText.end(), b, (s - b >= 3) ? s - 3 : s);
		} else if (s[1] == '!') {	// DOCTYPE, possibly with an internal subset
			int brackets = 0;
			char quote = 0;
			for (; *s; s++) {
				if (quote) { if (*s == quote) quote = 0; }
				else if (*s == '"' || *s == '\'') quote = *s;
				else if (*s == '[') brackets++;
				else if (*s == ']') brackets--;
				else if (*s == '>' && brackets <= 0) { s++; break; }
			}
		} else if (s[1] == '?') {
			s = nsvg__skipPast(s + 2, "?>");
		} else if (s[1] == '/') {
			char* name = s + 2;
			if (strncmp(name, "svg:", 4) == 0) name += 4;
			const size_t n = strcspn(name, " \t\r\n>");
			for (size_t i = stack.size() - 1; i > 0; i--) {
				const char* open = p->nodes[stack[i].node].name;
				if (strncmp(open, name, n) == 0 && open[n] == '\0') {
					stack.resize(i);
					break;
				}
			}
			s = nsvg__skipPast(name, ">");
		} else {
			char* name = ++s;
			while (*s && !nsvg__isspace(*s) && *s != '/' && *s != '>') s++;
			char* nameEnd = s;
			NSVGnode node;
			node.attr = static_cast<int>(p->attrs.size());
			node.nattr = 0;
			node.child = node.next = -1;
			bool closed = false;
			while (*s && *s != '<') {
				while (nsvg__isspace(*s)) s++;
				if (*s == '>') { s++; break; }
				if (*s == '/') { closed = true; s++; continue; }
				if (!*s || *s == '<') break;
				char* an = s;
				while (*s && !nsvg__isspace(*s) && *s != '=' && *s != '>' && *s != '/') s++;
				char* anEnd = s;
				while (nsvg__isspace(*s)) s++;
				if (*s != '=') continue;
				for (s++; nsvg__isspace(*s); s++) {}
				if (*s != '"' && *s != '\'') continue;
				const char quote = *s++;
				char* value = s;
				while (*s && *s != quote) s++;
				if (!*s) break;
				*s++ = '\0';
				*anEnd = '\0';
				nsvg__decodeEntities(value);
				p->attrs.push_back(an);
				p->attrs.push_back(value);
				node.nattr++;
			}
			*nameEnd = '\0';	// may overwrite the '/' or '>' which has been handled above
			if (strncmp(name, "svg:", 4) == 0) name += 4;
			node.name = name;
			node.tag = nsvg__tagId(name);

			const int index = static_cast<int>(p->nodes.size());
			Open& parent = stack.back();
			p->nodes.push_back(node);
			if (parent.lastChild >= 0)
				p->nodes[parent.lastChild].next = index;
			else if (parent.node >= 0)
				p->nodes[parent.node].child = index;
			parent.lastChild = index;
			if (!closed) {
				Open open = { index, -1 };
				stack.push_back(open);
			}
		}
	}

	for (int i = 0; i < static_cast<int>(p->nodes.size()); i++) {
		const char* id = nsvg__findAttr(p, i, "id");
		if (id != nullptr)
			p->ids.push_back(std::make_pair(id, i));
	}
	std::stable_sort(p->ids.begin(), p->ids.end(), nsvg__idLess);
}

/* CSS */

static bool nsvg__ruleLess(const NSVGcssRule& a, const NSVGcssRule& b)
{
	return a.specificity < b.specificity;
}

static int nsvg__isIdent(char c)
{
	return nsvg__isalpha(c) || nsvg__isdigit(c) || c == '-' || c == '_' || (c & 0x80);
}

// One compound selector, e.g. "path.cls-1#foo". Combinators and pseudo classes are not supported.
static void nsvg__parseSelector(NSVGparser* p, char* s, char* end, const char* decl)
{
	NSVGcssRule rule;
	memset(&rule, 0, sizeof(rule));
	rule.decl = decl;

	while (s < end && nsvg__isspace(*s)) s++;
	while (end > s && nsvg__isspace(end[-1])) end--;
	if (s == end) return;

	char* mark[8];
	int nmarks = 0;
	for (char* c = s; c < end; c++) {
		if (*c == '.' || *c == '#') {
			if (nmarks == 8) return;
			mark[nmarks++] = c;
		} else if (!nsvg__isIdent(*c) && *c != '*')
			return;
	}
	*end = '\0';
	if ((nmarks == 0 || mark[0] != s) && *s != '*') {
		rule.tag = s;
		rule.specificity = 1;
	}
	for (int i = 0; i < nmarks; i++) {
		if (*mark[i] == '#') {
			rule.id = mark[i] + 1;
			rule.specificity += 10000;
		} else if (rule.ncls < 4) {
			rule.cls[rule.ncls++] = mark[i] + 1;
			rule.specificity += 100;
		} else
			return;
	}
	for (int i = 0; i < nmarks; i++)
		*mark[i] = '\0';
	p->rules.push_back(rule);
}

static void nsvg__parseCSS(NSVGparser* p)
{
	if (p->cssText.empty()) return;
	p->cssText.push_back('\0');
	char* s = &p->cssText[0];

	for (char* c = strstr(s, "/*"); c != nullptr; c = strstr(c, "/*")) {
		char* e = nsvg__skipPast(c + 2, "*/");
		memset(c, ' ', static_cast<size_t>(e - c));
	}

	while (*s) {
		while (nsvg__isspace(*s)) s++;
		if (*s == '@') {	// at-rules are skipped together with their block
			int level = 0;
			for (; *s; s++) {
				if (*s == '{') level++;
				else if (*s == '}' && --level <= 0) { s++; break; }
				else if (*s == ';' && level == 0) { s++; break; }
			}
			continue;
		}
		char* sel = s;
		char* open = strchr(s, '{');
		if (open == nullptr) break;
		char* close = strchr(open + 1, '}');
		s = close != nullptr ? close + 1 : open + strlen(open);
		if (close != nullptr) *close = '\0';
		*open = '\0';
		while (sel < open) {
			char* comma = strchr(sel, ',');
			char* end = comma != nullptr ? comma : open;
			nsvg__parseSelector(p, sel, end, open + 1);
			sel = end + 1;
		}
	}
	// later rules of equal specificity win
	std::stable_sort(p->rules.begin(), p->rules.end(), nsvg__ruleLess);
}

static int nsvg__hasClass(const char* list, const char* cls)
{
	const size_t n = strlen(cls);
	while (*list) {
		while (nsvg__isspace(*list)) list++;
		const char* start = list;
		while (*list && !nsvg__isspace(*list)) list++;
		if (static_cast<size_t>(list - start) == n && memcmp(start, cls, n) == 0)
			return 1;
	}
	return 0;
}

// Computes p->attr for a node: presentation attributes, then style sheet rules, then the style attribute.
static void nsvg__computeStyle(NSVGparser* p, int node)
{
	NSVGattrib* attr = p->attr;
	const NSVGnode& n = p->nodes[node];
	const char* style = nullptr;
	const char* cls = nullptr;
	const char* id = nullptr;

	attr->display = 1;
	attr->selfOpacity = 1;
	attr->hasOwn = 0;
	attr->clipRef[0] = '\0';
	attr->maskRef[0] = '\0';

	for (int i = n.attr; i < n.attr + n.nattr * 2; i += 2) {
		const char* name = p->attrs[i];
		const char* value = p->attrs[i + 1];
		if (nsvg__isProperty(name))
			nsvg__applyProperty(p, name, value);
		else if (strcmp(name, "style") == 0)
			style = value;
		else if (strcmp(name, "class") == 0)
			cls = value;
		else if (strcmp(name, "id") == 0) {
			id = value;
			strncpy(attr->id, value, 63);
			attr->id[63] = '\0';
		}
	}

	for (size_t i = 0; i < p->rules.size(); i++) {
		const NSVGcssRule& r = p->rules[i];
		if (r.tag != nullptr && strcmp(r.tag, n.name) != 0) continue;
		if (r.id != nullptr && (id == nullptr || strcmp(r.id, id) != 0)) continue;
		int k = 0;
		while (k < r.ncls && cls != nullptr && nsvg__hasClass(cls, r.cls[k])) k++;
		if (k == r.ncls)
			nsvg__parseStyle(p, r.decl);
	}

	if (style != nullptr)
		nsvg__parseStyle(p, style);

	attr->opacity *= attr->selfOpacity;
	if (attr->hasOwn)
		nsvg__xformPremultiply(attr->xform, attr->own);
}

static void nsvg__initAttrib(NSVGattrib* a)
{
	memset(a, 0, sizeof(*a));
	nsvg__xformIdentity(a->xform);
	a->opacity = a->fillOpacity = a->strokeOpacity = a->stopOpacity = 1;
	a->fillAlpha = a->strokeAlpha = a->colorAlpha = a->stopAlpha = 1;
	a->strokeWidth = 1;
	a->strokeLineJoin = NSVG_JOIN_MITER;
	a->strokeLineCap = NSVG_CAP_BUTT;
	a->miterLimit = 4;
	a->fillRule = NSVG_FILLRULE_NONZERO;
	a->clipRule = NSVG_FILLRULE_NONZERO;
	a->fontSize = 16;
	a->hasFill = NSVG_HAS_COLOR;
	a->visible = 1;
	a->display = 1;
}

/* Gradients */

// Returns the index in p->gradients of the gradient defined by 'node', or -1.
static int nsvg__loadGradient(NSVGparser* p, int node, int depth)
{
	if (node < 0 || depth > 16)
		return -1;
	const int tag = p->nodes[node].tag;
	if (tag != NSVG_TAG_LINEARGRADIENT && tag != NSVG_TAG_RADIALGRADIENT)
		return -1;
	for (size_t i = 0; i < p->gradients.size(); i++)
		if (p->gradients[i].node == node)
			return static_cast<int>(i);

	static const char* const linearNames[] = { "x1", "y1", "x2", "y2" };
	static const char* const radialNames[] = { "cx", "cy", "r", "fx", "fy" };
	NSVGgradientData g;
	memset(&g, 0, sizeof(g));
	g.node = node;
	g.type = tag == NSVG_TAG_LINEARGRADIENT ? NSVG_PAINT_LINEAR_GRADIENT : NSVG_PAINT_RADIAL_GRADIENT;
	g.units = 1;	// objectBoundingBox
	nsvg__xformIdentity(g.xform);
	if (g.type == NSVG_PAINT_LINEAR_GRADIENT) {
		g.c[0] = g.c[1] = g.c[3] = nsvg__coord(0.0, NSVG_UNITS_PERCENT);
		g.c[2] = nsvg__coord(100.0, NSVG_UNITS_PERCENT);
	} else {
		g.c[0] = g.c[1] = g.c[2] = nsvg__coord(50.0, NSVG_UNITS_PERCENT);
	}

	const char* const* names = g.type == NSVG_PAINT_LINEAR_GRADIENT ? linearNames : radialNames;
	const int ncoords = g.type == NSVG_PAINT_LINEAR_GRADIENT ? 4 : 5;
	const char* v;
	for (int i = 0; i < ncoords; i++) {
		if ((v = nsvg__findAttr(p, node, names[i])) != nullptr) {
			g.c[i] = nsvg__parseCoordinateRaw(v);
			g.set |= 1u << i;
		}
	}
	if ((v = nsvg__findAttr(p, node, "gradientUnits")) != nullptr) {
		g.units = strcmp(v, "objectBoundingBox") == 0;
		g.set |= NSVG_GRAD_UNITS;
	}
	if ((v = nsvg__findAttr(p, node, "spreadMethod")) != nullptr) {
		g.spread = strcmp(v, "reflect") == 0 ? NSVG_SPREAD_REFLECT : (strcmp(v, "repeat") == 0 ? NSVG_SPREAD_REPEAT : NSVG_SPREAD_PAD);
		g.set |= NSVG_GRAD_SPREAD;
	}
	if ((v = nsvg__findAttr(p, node, "gradientTransform")) != nullptr) {
		nsvg__parseTransform(g.xform, v);
		g.set |= NSVG_GRAD_XFORM;
	}

	// the stops
	NSVGattrib base, stop;
	NSVGattrib* saved = p->attr;
	nsvg__initAttrib(&base);
	p->attr = &base;
	nsvg__computeStyle(p, node);
	g.stopStart = static_cast<int>(p->stops.size());
	double last = 0.0;
	for (int c = p->nodes[node].child; c >= 0; c = p->nodes[c].next) {
		if (p->nodes[c].tag != NSVG_TAG_STOP)
			continue;
		stop = base;
		p->attr = &stop;
		nsvg__computeStyle(p, c);
		NSVGgradientStop s;
		double offset = 0.0;
		if ((v = nsvg__findAttr(p, c, "offset")) != nullptr) {
			const NSVGcoordinate co = nsvg__parseCoordinateRaw(v);
			offset = co.units == NSVG_UNITS_PERCENT ? co.value / 100.0 : co.value;
		}
		// offsets never decrease
		last = s.offset = nsvg__maxf(last, nsvg__clamp01(offset));
		s.color = stop.stopColor | (static_cast<unsigned int>(nsvg__clamp01(stop.stopOpacity * stop.stopAlpha) * 255 + 0.5) << 24);
		p->stops.push_back(s);
		g.nstops++;
	}
	p->attr = saved;

	// inherit whatever is not given from the referenced gradient
	const char* href = nsvg__findHref(p, node);
	const size_t index = p->gradients.size();
	p->gradients.push_back(g);		// inserted before recursing, so reference loops terminate
	if (href != nullptr && *href == '#') {
		const int ref = nsvg__loadGradient(p, nsvg__findId(p, href + 1), depth + 1);
		if (ref >= 0) {
			const NSVGgradientData r = p->gradients[ref];
			NSVGgradientData& d = p->gradients[index];
			if (r.type == d.type) {
				for (int i = 0; i < ncoords; i++)
					if (!(d.set & (1u << i)) && (r.set & (1u << i))) {
						d.c[i] = r.c[i];
						d.set |= 1u << i;
					}
			}
			if (!(d.set & NSVG_GRAD_UNITS) && (r.set & NSVG_GRAD_UNITS)) { d.units = r.units; d.set |= NSVG_GRAD_UNITS; }
			if (!(d.set & NSVG_GRAD_SPREAD) && (r.set & NSVG_GRAD_SPREAD)) { d.spread = r.spread; d.set |= NSVG_GRAD_SPREAD; }
			if (!(d.set & NSVG_GRAD_XFORM) && (r.set & NSVG_GRAD_XFORM)) { memcpy(d.xform, r.xform, sizeof(d.xform)); d.set |= NSVG_GRAD_XFORM; }
			if (d.nstops == 0) { d.stopStart = r.stopStart; d.nstops = r.nstops; }
		}
	}
	return static_cast<int>(index);
}

static unsigned int nsvg__scaleAlpha(unsigned int color, double alpha)
{
	const unsigned int a = static_cast<unsigned int>((color >> 24) * nsvg__clamp01(alpha) + 0.5);
	return (color & 0x00FFFFFF) | (a << 24);
}

// Fills 'paint' from the gradient 'id' for the given shape. Returns 0 if there is no usable gradient.
static int nsvg__createGradient(NSVGparser* p, const char* id, const double* localBounds, const double* shapeXform, double opacity, NSVGpaint* paint)
{
	const int index = nsvg__loadGradient(p, nsvg__findId(p, id), 0);
	if (index < 0)
		return 0;
	const NSVGgradientData& data = p->gradients[index];
	if (data.nstops == 0)
		return 0;
	const NSVGgradientStop* stops = &p->stops[data.stopStart];
	const int nstops = data.nstops;

	double ox = 0, oy = 0, sw = 1, sh = 1;
	NSVGcoordinate c[5];
	for (int i = 0; i < 5; i++)
		c[i] = data.c[i];
	if (data.units) {
		// coordinates are fractions of the bounding box, whether written as numbers or percentages
		if (!(localBounds[2] - localBounds[0] > 0) || !(localBounds[3] - localBounds[1] > 0))
			return 0;
		for (int i = 0; i < 5; i++)
			if (c[i].units == NSVG_UNITS_PERCENT) {
				c[i].value /= 100.0;
				c[i].units = NSVG_UNITS_USER;
			}
	} else {
		ox = p->vpMinx;
		oy = p->vpMiny;
		sw = p->vpWidth;
		sh = p->vpHeight;
	}
	const double sl = data.units ? 1.0 : nsvg__viewportDiagonal(p);

	double g[6], fx = 0, fy = 0;
	int degenerate;
	if (data.type == NSVG_PAINT_LINEAR_GRADIENT) {
		const double x1 = nsvg__convertToPixels(p, c[0], ox, sw);
		const double y1 = nsvg__convertToPixels(p, c[1], oy, sh);
		const double dx = nsvg__convertToPixels(p, c[2], ox, sw) - x1;
		const double dy = nsvg__convertToPixels(p, c[3], oy, sh) - y1;
		// Transform aligned to the line
		g[0] = dy; g[1] = -dx;
		g[2] = dx; g[3] = dy;
		g[4] = x1; g[5] = y1;
		degenerate = dx*dx + dy*dy < 1e-12;
	} else {
		const double cx = nsvg__convertToPixels(p, c[0], ox, sw);
		const double cy = nsvg__convertToPixels(p, c[1], oy, sh);
		const double r = nsvg__convertToPixels(p, c[2], 0, sl);
		// Transform aligned to the circle
		g[0] = r; g[1] = 0;
		g[2] = 0; g[3] = r;
		g[4] = cx; g[5] = cy;
		degenerate = !(r > 1e-6);
		if (!degenerate) {
			if (data.set & (1u << 3)) fx = (nsvg__convertToPixels(p, c[3], ox, sw) - cx) / r;
			if (data.set & (1u << 4)) fy = (nsvg__convertToPixels(p, c[4], oy, sh) - cy) / r;
			const double d = sqrt(fx*fx + fy*fy);
			if (d > 0.99) {	// the focal point has to lie inside the circle
				fx *= 0.99 / d;
				fy *= 0.99 / d;
			}
		}
	}

	if (nstops == 1 || degenerate) {
		paint->type = NSVG_PAINT_COLOR;
		paint->color = nsvg__scaleAlpha(stops[nstops - 1].color, opacity);
		return 1;
	}

	NSVGgradient* grad = static_cast<NSVGgradient*>(malloc(sizeof(NSVGgradient) + sizeof(NSVGgradientStop)*(nstops-1)));
	if (grad == nullptr)
		return 0;
	memcpy(grad->xform, g, sizeof(g));
	double t[6];
	memcpy(t, data.xform, sizeof(t));
	nsvg__xformMultiply(grad->xform, t);
	if (data.units) {
		t[0] = localBounds[2] - localBounds[0]; t[1] = 0;
		t[2] = 0; t[3] = localBounds[3] - localBounds[1];
		t[4] = localBounds[0]; t[5] = localBounds[1];
		nsvg__xformMultiply(grad->xform, t);
	}
	memcpy(t, shapeXform, sizeof(t));
	nsvg__xformMultiply(grad->xform, t);

	grad->spread = data.spread;
	grad->fx = fx;
	grad->fy = fy;
	grad->nstops = nstops;
	for (int i = 0; i < nstops; i++) {
		grad->stops[i].offset = stops[i].offset;
		grad->stops[i].color = nsvg__scaleAlpha(stops[i].color, opacity);
	}
	paint->type = data.type;
	paint->gradient = grad;
	return 1;
}

/* Shapes */

static void nsvg__linkShape(NSVGparser* p, NSVGshape* shape)
{
	if (p->image->shapes == nullptr)
		p->image->shapes = shape;
	else
		p->shapesTail->next = shape;
	p->shapesTail = shape;
}

static void nsvg__setPaint(NSVGparser* p, NSVGpaint* paint, char has, unsigned int color, double alpha,
						   const char* ref, char fallback, double opacity, const double* localBounds)
{
	const NSVGattrib* attr = p->attr;
	paint->type = NSVG_PAINT_NONE;
	if (has == NSVG_HAS_URL) {
		if (nsvg__createGradient(p, ref, localBounds, attr->xform, opacity, paint) || !fallback)
			return;
	} else if (has == NSVG_HAS_CURRENT) {
		color = attr->color;
		alpha = attr->colorAlpha;
	} else if (has != NSVG_HAS_COLOR)
		return;
	paint->type = NSVG_PAINT_COLOR;
	paint->color = color | (static_cast<unsigned int>(nsvg__clamp01(alpha * opacity) * 255 + 0.5) << 24);
}

static NSVGshape* nsvg__addShape(NSVGparser* p)
{
	NSVGattrib* attr = p->attr;
	NSVGshape* shape;
	NSVGpath* path;
	int i;

	if (p->plist == nullptr)
		return nullptr;

	shape = (attr->visible || p->inClip) ? static_cast<NSVGshape*>(calloc(1, sizeof(NSVGshape))) : nullptr;
	if (shape == nullptr) {
		nsvg__deletePaths(p->plist);
		p->plist = nullptr;
		return nullptr;
	}

	memcpy(shape->id, attr->id, sizeof shape->id);
	const double scale = nsvg__getAverageScale(attr->xform);
	shape->strokeWidth = attr->strokeWidth * scale;
	shape->strokeDashOffset = attr->strokeDashOffset * scale;
	shape->strokeDashCount = static_cast<char>(attr->strokeDashCount);
	for (i = 0; i < attr->strokeDashCount; i++)
		shape->strokeDashArray[i] = attr->strokeDashArray[i] * scale;
	shape->strokeLineJoin = attr->strokeLineJoin;
	shape->strokeLineCap = attr->strokeLineCap;
	shape->miterLimit = attr->miterLimit;
	shape->fillRule = attr->fillRule;
	shape->opacity = attr->opacity;
	shape->flags = NSVG_FLAGS_VISIBLE | (attr->strokeFirst ? NSVG_FLAGS_STROKE_FIRST : 0);

	shape->paths = p->plist;
	p->plist = nullptr;

	// Calculate shape bounds
	memcpy(shape->bounds, shape->paths->bounds, sizeof shape->bounds);
	for (path = shape->paths->next; path != nullptr; path = path->next) {
		shape->bounds[0] = nsvg__minf(shape->bounds[0], path->bounds[0]);
		shape->bounds[1] = nsvg__minf(shape->bounds[1], path->bounds[1]);
		shape->bounds[2] = nsvg__maxf(shape->bounds[2], path->bounds[2]);
		shape->bounds[3] = nsvg__maxf(shape->bounds[3], path->bounds[3]);
	}

	if (p->inClip == 1) {
		// only the geometry of a clipPath counts
		shape->fill.type = NSVG_PAINT_COLOR;
		shape->fill.color = 0xFFFFFFFF;
		shape->stroke.type = NSVG_PAINT_NONE;
		shape->fillRule = attr->clipRule;
		shape->opacity = 1;
	} else {
		double inv[6], localBounds[4] = {0, 0, 0, 0};
		if (attr->hasFill == NSVG_HAS_URL || attr->hasStroke == NSVG_HAS_URL) {
			nsvg__xformInverse(inv, attr->xform);
			nsvg__getLocalBounds(localBounds, shape, inv);
		}
		nsvg__setPaint(p, &shape->fill, attr->hasFill, attr->fillColor, attr->fillAlpha, attr->fillRef,
					   attr->fillFallback, attr->fillOpacity, localBounds);
		nsvg__setPaint(p, &shape->stroke, attr->hasStroke, attr->strokeColor, attr->strokeAlpha, attr->strokeRef,
					   attr->strokeFallback, attr->strokeOpacity, localBounds);
	}

	nsvg__linkShape(p, shape);
	return shape;
}

static void nsvg__addPath(NSVGparser* p, char closed)
{
	NSVGattrib* attr = p->attr;
	NSVGpath* path;
	double bounds[4];
	int i;

	if (p->npts < 4)
		return;

	if (closed)
		nsvg__lineTo(p, p->pts[0], p->pts[1]);

	// Expect 1 + N*3 points (N = number of cubic bezier segments).
	if ((p->npts % 3) != 1)
		return;

	path = static_cast<NSVGpath*>(calloc(1, sizeof(NSVGpath)));
	if (path == nullptr) return;
	path->pts = static_cast<double*>(malloc(p->npts*2*sizeof(double)));
	if (path->pts == nullptr) {
		free(path);
		return;
	}
	path->closed = closed;
	path->npts = p->npts;

	// Transform path.
	for (i = 0; i < p->npts; ++i)
		nsvg__xformPoint(&path->pts[i*2], &path->pts[i*2+1], p->pts[i*2], p->pts[i*2+1], attr->xform);

	// Find bounds
	for (i = 0; i < path->npts-1; i += 3) {
		nsvg__curveBounds(bounds, &path->pts[i*2]);
		if (i == 0) {
			memcpy(path->bounds, bounds, sizeof bounds);
		} else {
			path->bounds[0] = nsvg__minf(path->bounds[0], bounds[0]);
			path->bounds[1] = nsvg__minf(path->bounds[1], bounds[1]);
			path->bounds[2] = nsvg__maxf(path->bounds[2], bounds[2]);
			path->bounds[3] = nsvg__maxf(path->bounds[3], bounds[3]);
		}
	}

	path->next = p->plist;
	p->plist = path;
}

static int nsvg__getArgsPerElement(char cmd)
{
	switch (cmd) {
		case 'v':
		case 'V':
		case 'h':
		case 'H':
			return 1;
		case 'm':
		case 'M':
		case 'l':
		case 'L':
		case 't':
		case 'T':
			return 2;
		case 'q':
		case 'Q':
		case 's':
		case 'S':
			return 4;
		case 'c':
		case 'C':
			return 6;
		case 'a':
		case 'A':
			return 7;
		case 'z':
		case 'Z':
			return 0;
	}
	return -1;
}

static void nsvg__pathMoveTo(NSVGparser* p, double* cpx, double* cpy, double* args, int rel)
{
	if (rel) {
		*cpx += args[0];
		*cpy += args[1];
	} else {
		*cpx = args[0];
		*cpy = args[1];
	}
	nsvg__moveTo(p, *cpx, *cpy);
}

static void nsvg__pathLineTo(NSVGparser* p, double* cpx, double* cpy, double* args, int rel)
{
	if (rel) {
		*cpx += args[0];
		*cpy += args[1];
	} else {
		*cpx = args[0];
		*cpy = args[1];
	}
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathHLineTo(NSVGparser* p, double* cpx, double* cpy, double* args, int rel)
{
	if (rel)
		*cpx += args[0];
	else
		*cpx = args[0];
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathVLineTo(NSVGparser* p, double* cpx, double* cpy, double* args, int rel)
{
	if (rel)
		*cpy += args[0];
	else
		*cpy = args[0];
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathCubicBezTo(NSVGparser* p, double* cpx, double* cpy,
								 double* cpx2, double* cpy2, double* args, int rel)
{
	double x2, y2, cx1, cy1, cx2, cy2;

	if (rel) {
		cx1 = *cpx + args[0];
		cy1 = *cpy + args[1];
		cx2 = *cpx + args[2];
		cy2 = *cpy + args[3];
		x2 = *cpx + args[4];
		y2 = *cpy + args[5];
	} else {
		cx1 = args[0];
		cy1 = args[1];
		cx2 = args[2];
		cy2 = args[3];
		x2 = args[4];
		y2 = args[5];
	}

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx2;
	*cpy2 = cy2;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathCubicBezShortTo(NSVGparser* p, double* cpx, double* cpy,
									double* cpx2, double* cpy2, double* args, int rel)
{
	double x1, y1, x2, y2, cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		cx2 = *cpx + args[0];
		cy2 = *cpy + args[1];
		x2 = *cpx + args[2];
		y2 = *cpy + args[3];
	} else {
		cx2 = args[0];
		cy2 = args[1];
		x2 = args[2];
		y2 = args[3];
	}

	cx1 = 2*x1 - *cpx2;
	cy1 = 2*y1 - *cpy2;

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx2;
	*cpy2 = cy2;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathQuadBezTo(NSVGparser* p, double* cpx, double* cpy,
								double* cpx2, double* cpy2, double* args, int rel)
{
	double x1, y1, x2, y2, cx, cy;
	double cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		cx = *cpx + args[0];
		cy = *cpy + args[1];
		x2 = *cpx + args[2];
		y2 = *cpy + args[3];
	} else {
		cx = args[0];
		cy = args[1];
		x2 = args[2];
		y2 = args[3];
	}

	// Convert to cubic bezier
	cx1 = x1 + 2.0/3.0*(cx - x1);
	cy1 = y1 + 2.0/3.0*(cy - y1);
	cx2 = x2 + 2.0/3.0*(cx - x2);
	cy2 = y2 + 2.0/3.0*(cy - y2);

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx;
	*cpy2 = cy;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathQuadBezShortTo(NSVGparser* p, double* cpx, double* cpy,
									 double* cpx2, double* cpy2, double* args, int rel)
{
	double x1, y1, x2, y2, cx, cy;
	double cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		x2 = *cpx + args[0];
		y2 = *cpy + args[1];
	} else {
		x2 = args[0];
		y2 = args[1];
	}

	cx = 2*x1 - *cpx2;
	cy = 2*y1 - *cpy2;

	// Convert to cubix bezier
	cx1 = x1 + 2.0/3.0*(cx - x1);
	cy1 = y1 + 2.0/3.0*(cy - y1);
	cx2 = x2 + 2.0/3.0*(cx - x2);
	cy2 = y2 + 2.0/3.0*(cy - y2);

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx;
	*cpy2 = cy;
	*cpx = x2;
	*cpy = y2;
}

static double nsvg__sqr(double x) { return x*x; }
static double nsvg__vmag(double x, double y) { return sqrt(x*x + y*y); }

static double nsvg__vecrat(double ux, double uy, double vx, double vy)
{
	return (ux*vx + uy*vy) / (nsvg__vmag(ux,uy) * nsvg__vmag(vx,vy));
}

static double nsvg__vecang(double ux, double uy, double vx, double vy)
{
	double r = nsvg__vecrat(ux,uy, vx,vy);
	if (r < -1.0) r = -1.0;
	if (r > 1.0) r = 1.0;
	return ((ux*vy < uy*vx) ? -1.0 : 1.0) * acos(r);
}

static void nsvg__pathArcTo(NSVGparser* p, double* cpx, double* cpy, double* args, int rel)
{
	// Ported from canvg (https://code.google.com/p/canvg/)
	double rx, ry, rotx;
	double x1, y1, x2, y2, cx, cy, dx, dy, d;
	double x1p, y1p, cxp, cyp, s, sa, sb;
	double ux, uy, vx, vy, a1, da;
	double x, y, tanx, tany, px = 0, py = 0, ptanx = 0, ptany = 0, t[6];
	double sinrx, cosrx;
	int fa, fs;
	int i, ndivs;
	double hda, kappa;

	rx = fabs(args[0]);				// y radius
	ry = fabs(args[1]);				// x radius
	rotx = args[2] / 180.0 * NSVG_PI;		// x rotation angle
	fa = fabs(args[3]) > 1e-6 ? 1 : 0;	// Large arc
	fs = fabs(args[4]) > 1e-6 ? 1 : 0;	// Sweep direction
	x1 = *cpx;							// start point
	y1 = *cpy;
	if (rel) {							// end point
		x2 = *cpx + args[5];
		y2 = *cpy + args[6];
	} else {
		x2 = args[5];
		y2 = args[6];
	}

	dx = x1 - x2;
	dy = y1 - y2;
	d = sqrt(dx*dx + dy*dy);
	if (d < 1e-6 || rx < 1e-6 || ry < 1e-6) {
		// The arc degenerates to a line
		nsvg__lineTo(p, x2, y2);
		*cpx = x2;
		*cpy = y2;
		return;
	}

	sinrx = sin(rotx);
	cosrx = cos(rotx);

	// Convert to center point parameterization.
	// http://www.w3.org/TR/SVG11/implnote.html#ArcImplementationNotes
	// 1) Compute x1', y1'
	x1p = cosrx * dx / 2.0 + sinrx * dy / 2.0;
	y1p = -sinrx * dx / 2.0 + cosrx * dy / 2.0;
	d = nsvg__sqr(x1p)/nsvg__sqr(rx) + nsvg__sqr(y1p)/nsvg__sqr(ry);
	if (d > 1) {
		d = sqrt(d);
		rx *= d;
		ry *= d;
	}
	// 2) Compute cx', cy'
	s = 0.0;
	sa = nsvg__sqr(rx)*nsvg__sqr(ry) - nsvg__sqr(rx)*nsvg__sqr(y1p) - nsvg__sqr(ry)*nsvg__sqr(x1p);
	sb = nsvg__sqr(rx)*nsvg__sqr(y1p) + nsvg__sqr(ry)*nsvg__sqr(x1p);
	if (sa < 0.0) sa = 0.0;
	if (sb > 0.0)
		s = sqrt(sa / sb);
	if (fa == fs)
		s = -s;
	cxp = s * rx * y1p / ry;
	cyp = s * -ry * x1p / rx;

	// 3) Compute cx,cy from cx',cy'
	cx = (x1 + x2)/2.0 + cosrx*cxp - sinrx*cyp;
	cy = (y1 + y2)/2.0 + sinrx*cxp + cosrx*cyp;

	// 4) Calculate theta1, and delta theta.
	ux = (x1p - cxp) / rx;
	uy = (y1p - cyp) / ry;
	vx = (-x1p - cxp) / rx;
	vy = (-y1p - cyp) / ry;
	a1 = nsvg__vecang(1.0,0.0, ux,uy);	// Initial angle
	da = nsvg__vecang(ux,uy, vx,vy);		// Delta angle

//	if (vecrat(ux,uy,vx,vy) <= -1.0) da = NSVG_PI;
//	if (vecrat(ux,uy,vx,vy) >= 1.0) da = 0;

	if (fs == 0 && da > 0)
		da -= 2 * NSVG_PI;
	else if (fs == 1 && da < 0)
		da += 2 * NSVG_PI;

	// Approximate the arc using cubic spline segments.
	t[0] = cosrx; t[1] = sinrx;
	t[2] = -sinrx; t[3] = cosrx;
	t[4] = cx; t[5] = cy;

	// Split arc into max 90 degree segments.
	// The loop assumes an iteration per end point (including start and end), this +1.
	ndivs = static_cast<int>(fabs(da) / (NSVG_PI*0.5) + 1.0);
	hda = (da / static_cast<double>(ndivs)) / 2.0;
	// Fix division by 0: avoid cotangens around 0 (infinite)
	if ((hda < 1e-3) && (hda > -1e-3))
		hda *= 0.5;
	else
		hda = (1.0 - cosf(hda)) / sinf(hda);
	kappa = fabsf(4.0 / 3.0 * hda);
	if (da < 0.0)
		kappa = -kappa;

	for (i = 0; i <= ndivs; i++) {
		double a;
		a = a1 + da * (static_cast<double>(i) / static_cast<double>(ndivs));
		dx = cos(a);
		dy = sin(a);
		nsvg__xformPoint(&x, &y, dx*rx, dy*ry, t); // position
		nsvg__xformVec(&tanx, &tany, -dy*rx * kappa, dx*ry * kappa, t); // tangent
		if (i > 0)
			nsvg__cubicBezTo(p, px+ptanx,py+ptany, x-tanx, y-tany, x, y);
		px = x;
		py = y;
		ptanx = tanx;
		ptany = tany;
	}

	*cpx = x2;
	*cpy = y2;
}

static void nsvg__parsePathData(NSVGparser* p, const char* s)
{
	double args[8];
	double cpx = 0, cpy = 0, cpx2 = 0, cpy2 = 0;
	char cmd = '\0';
	char initPoint = 0;
	int nargs = 0, rargs = 0;

	nsvg__resetPath(p);
	for (;;) {
		s = nsvg__skipSep(s);
		if (!*s) break;
		if (nsvg__isalpha(*s)) {
			cmd = *s++;
			nargs = 0;
			rargs = nsvg__getArgsPerElement(cmd);
			if (rargs < 0) break;	// unknown command: render up to here
			if (cmd == 'M' || cmd == 'm') {
				// Commit path and start a new subpath.
				if (p->npts > 0)
					nsvg__addPath(p, 0);
				nsvg__resetPath(p);
			} else if (!initPoint) {
				break;				// a path has to start with a moveTo
			} else if (cmd == 'Z' || cmd == 'z') {
				if (p->npts > 0) {
					// Move current point to first point
					cpx = p->pts[0];
					cpy = p->pts[1];
					cpx2 = cpx; cpy2 = cpy;
					nsvg__addPath(p, 1);
				}
				nsvg__resetPath(p);
				nsvg__moveTo(p, cpx, cpy);
			}
			continue;
		}
		if (cmd == '\0' || rargs == 0) break;
		if ((cmd == 'A' || cmd == 'a') && (nargs == 3 || nargs == 4)) {
			// flags may be written without separators
			if (*s != '0' && *s != '1') break;
			args[nargs++] = *s++ - '0';
		} else {
			if (!nsvg__number(&s, &args[nargs])) break;
			nargs++;
		}
		if (nargs < rargs)
			continue;

		const int rel = (cmd >= 'a') ? 1 : 0;
		switch (cmd | 0x20) {
			case 'm':
				nsvg__pathMoveTo(p, &cpx, &cpy, args, rel);
				// Moveto can be followed by multiple coordinate pairs, which should be treated as linetos.
				cmd = rel ? 'l' : 'L';
				rargs = 2;
				cpx2 = cpx; cpy2 = cpy;
				initPoint = 1;
				break;
			case 'l':
				nsvg__pathLineTo(p, &cpx, &cpy, args, rel);
				cpx2 = cpx; cpy2 = cpy;
				break;
			case 'h':
				nsvg__pathHLineTo(p, &cpx, &cpy, args, rel);
				cpx2 = cpx; cpy2 = cpy;
				break;
			case 'v':
				nsvg__pathVLineTo(p, &cpx, &cpy, args, rel);
				cpx2 = cpx; cpy2 = cpy;
				break;
			case 'c':
				nsvg__pathCubicBezTo(p, &cpx, &cpy, &cpx2, &cpy2, args, rel);
				break;
			case 's':
				nsvg__pathCubicBezShortTo(p, &cpx, &cpy, &cpx2, &cpy2, args, rel);
				break;
			case 'q':
				nsvg__pathQuadBezTo(p, &cpx, &cpy, &cpx2, &cpy2, args, rel);
				break;
			case 't':
				nsvg__pathQuadBezShortTo(p, &cpx, &cpy, &cpx2, &cpy2, args, rel);
				break;
			case 'a':
				nsvg__pathArcTo(p, &cpx, &cpy, args, rel);
				cpx2 = cpx; cpy2 = cpy;
				break;
		}
		nargs = 0;
	}
	if (p->npts)
		nsvg__addPath(p, 0);
}

static double nsvg__length(NSVGparser* p, int node, const char* name, double orig, double length, double def)
{
	const char* v = nsvg__findAttr(p, node, name);
	return v != nullptr ? nsvg__parseCoordinate(p, v, orig, length) : def;
}

static double nsvg__lengthX(NSVGparser* p, int node, const char* name)
{
	return nsvg__length(p, node, name, p->vpMinx, p->vpWidth, 0.0);
}

static double nsvg__lengthY(NSVGparser* p, int node, const char* name)
{
	return nsvg__length(p, node, name, p->vpMiny, p->vpHeight, 0.0);
}

static void nsvg__rectPath(NSVGparser* p, double x, double y, double w, double h)
{
	nsvg__resetPath(p);
	nsvg__moveTo(p, x, y);
	nsvg__lineTo(p, x+w, y);
	nsvg__lineTo(p, x+w, y+h);
	nsvg__lineTo(p, x, y+h);
	nsvg__addPath(p, 1);
}

static void nsvg__parseRect(NSVGparser* p, int node)
{
	const double x = nsvg__lengthX(p, node, "x");
	const double y = nsvg__lengthY(p, node, "y");
	const double w = nsvg__length(p, node, "width", 0.0, p->vpWidth, 0.0);
	const double h = nsvg__length(p, node, "height", 0.0, p->vpHeight, 0.0);
	double rx = nsvg__length(p, node, "rx", 0.0, p->vpWidth, -1.0);	// -1 marks not set
	double ry = nsvg__length(p, node, "ry", 0.0, p->vpHeight, -1.0);

	if (rx < 0.0 && ry > 0.0) rx = ry;
	if (ry < 0.0 && rx > 0.0) ry = rx;
	if (rx < 0.0) rx = 0.0;
	if (ry < 0.0) ry = 0.0;
	if (rx > w/2.0) rx = w/2.0;
	if (ry > h/2.0) ry = h/2.0;

	if (!(w > 0.0 && h > 0.0))
		return;

	const bool square = rx < 0.00001 || ry < 0.0001;
	if (square) {
		nsvg__rectPath(p, x, y, w, h);
	} else {
		// Rounded rectangle
		nsvg__resetPath(p);
		nsvg__moveTo(p, x+rx, y);
		nsvg__lineTo(p, x+w-rx, y);
		nsvg__cubicBezTo(p, x+w-rx*(1-NSVG_KAPPA90), y, x+w, y+ry*(1-NSVG_KAPPA90), x+w, y+ry);
		nsvg__lineTo(p, x+w, y+h-ry);
		nsvg__cubicBezTo(p, x+w, y+h-ry*(1-NSVG_KAPPA90), x+w-rx*(1-NSVG_KAPPA90), y+h, x+w-rx, y+h);
		nsvg__lineTo(p, x+rx, y+h);
		nsvg__cubicBezTo(p, x+rx*(1-NSVG_KAPPA90), y+h, x, y+h-ry*(1-NSVG_KAPPA90), x, y+h-ry);
		nsvg__lineTo(p, x, y+ry);
		nsvg__cubicBezTo(p, x, y+ry*(1-NSVG_KAPPA90), x+rx*(1-NSVG_KAPPA90), y, x+rx, y);
		nsvg__addPath(p, 1);
	}

	NSVGshape* shape = nsvg__addShape(p);
	const double* t = p->attr->xform;
	if (shape != nullptr && square && fabs(t[1]) < 1e-9 && fabs(t[2]) < 1e-9)
		shape->flags |= NSVG_FLAGS_RECT;
}

static void nsvg__parseEllipse(NSVGparser* p, int node, bool circle)
{
	const double cx = nsvg__lengthX(p, node, "cx");
	const double cy = nsvg__lengthY(p, node, "cy");
	double rx, ry;
	if (circle) {
		rx = ry = nsvg__length(p, node, "r", 0.0, nsvg__viewportDiagonal(p), 0.0);
	} else {
		rx = nsvg__length(p, node, "rx", 0.0, p->vpWidth, -1.0);
		ry = nsvg__length(p, node, "ry", 0.0, p->vpHeight, -1.0);
		if (rx < 0.0) rx = ry;
		if (ry < 0.0) ry = rx;
	}

	if (!(rx > 0.0 && ry > 0.0))
		return;

	nsvg__resetPath(p);
	nsvg__moveTo(p, cx+rx, cy);
	nsvg__cubicBezTo(p, cx+rx, cy+ry*NSVG_KAPPA90, cx+rx*NSVG_KAPPA90, cy+ry, cx, cy+ry);
	nsvg__cubicBezTo(p, cx-rx*NSVG_KAPPA90, cy+ry, cx-rx, cy+ry*NSVG_KAPPA90, cx-rx, cy);
	nsvg__cubicBezTo(p, cx-rx, cy-ry*NSVG_KAPPA90, cx-rx*NSVG_KAPPA90, cy-ry, cx, cy-ry);
	nsvg__cubicBezTo(p, cx+rx*NSVG_KAPPA90, cy-ry, cx+rx, cy-ry*NSVG_KAPPA90, cx+rx, cy);
	nsvg__addPath(p, 1);
	nsvg__addShape(p);
}

static void nsvg__parseLine(NSVGparser* p, int node)
{
	nsvg__resetPath(p);
	nsvg__moveTo(p, nsvg__lengthX(p, node, "x1"), nsvg__lengthY(p, node, "y1"));
	nsvg__lineTo(p, nsvg__lengthX(p, node, "x2"), nsvg__lengthY(p, node, "y2"));
	nsvg__addPath(p, 0);
	nsvg__addShape(p);
}

static void nsvg__parsePoly(NSVGparser* p, int node, char closeFlag)
{
	const char* s = nsvg__findAttr(p, node, "points");
	if (s == nullptr)
		return;

	nsvg__resetPath(p);
	for (;;) {
		double x, y;
		s = nsvg__skipSep(s);
		if (!nsvg__number(&s, &x)) break;
		s = nsvg__skipSep(s);
		if (!nsvg__number(&s, &y)) break;
		if (p->npts == 0)
			nsvg__moveTo(p, x, y);
		else
			nsvg__lineTo(p, x, y);
	}
	nsvg__addPath(p, closeFlag);
	nsvg__addShape(p);
}

static double nsvg__viewAlign(double content, double container, int type)
{
	if (type == NSVG_ALIGN_MIN)
		return 0;
	else if (type == NSVG_ALIGN_MAX)
		return container - content;
	// mid
	return (container - content) * 0.5;
}

static void nsvg__parseAspectRatio(const char* s, int* alignX, int* alignY, int* alignType)
{
	*alignX = *alignY = NSVG_ALIGN_MID;
	*alignType = NSVG_ALIGN_MEET;
	if (s == nullptr)
		return;
	if (strstr(s, "none") != nullptr) {
		*alignType = NSVG_ALIGN_NONE;
		return;
	}
	if (strstr(s, "xMin") != nullptr) *alignX = NSVG_ALIGN_MIN;
	else if (strstr(s, "xMax") != nullptr) *alignX = NSVG_ALIGN_MAX;
	if (strstr(s, "YMin") != nullptr) *alignY = NSVG_ALIGN_MIN;
	else if (strstr(s, "YMax") != nullptr) *alignY = NSVG_ALIGN_MAX;
	if (strstr(s, "slice") != nullptr) *alignType = NSVG_ALIGN_SLICE;
}

static int nsvg__parseViewBox(const char* s, double* vb)
{
	if (s == nullptr)
		return 0;
	for (int i = 0; i < 4; i++) {
		s = nsvg__skipSep(s);
		if (!nsvg__number(&s, &vb[i])) return 0;
	}
	return 1;
}

static int nsvg__base64(char c)
{
	if (c >= 'A' && c <= 'Z') return c - 'A';
	if (c >= 'a' && c <= 'z') return c - 'a' + 26;
	if (c >= '0' && c <= '9') return c - '0' + 52;
	if (c == '+') return 62;
	if (c == '/') return 63;
	return -1;
}

// Embedded PNG images. The pixels are only decoded by the rasterizer.
static void nsvg__parseImage(NSVGparser* p, int node)
{
	const char* href = nsvg__findHref(p, node);
	if (p->inClip == 1 || href == nullptr || strncmp(href, "data:image/png", 14) != 0)
		return;
	href = strstr(href, "base64,");
	if (href == nullptr)
		return;
	href += 7;

	unsigned char* data = static_cast<unsigned char*>(malloc(strlen(href) / 4 * 3 + 3));
	if (data == nullptr)
		return;
	size_t size = 0;
	unsigned int acc = 0;
	int bits = 0;
	for (; *href && *href != '='; href++) {
		const int v = nsvg__base64(*href);
		if (v < 0) continue;
		acc = (acc << 6) | static_cast<unsigned int>(v);
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			data[size++] = static_cast<unsigned char>(acc >> bits);
		}
	}

	static const unsigned char signature[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	double iw = 0, ih = 0;
	if (size > 24 && memcmp(data, signature, 8) == 0) {
		iw = static_cast<double>((data[16] << 24) | (data[17] << 16) | (data[18] << 8) | data[19]);
		ih = static_cast<double>((data[20] << 24) | (data[21] << 16) | (data[22] << 8) | data[23]);
	}

	double x = nsvg__lengthX(p, node, "x");
	double y = nsvg__lengthY(p, node, "y");
	double w = nsvg__length(p, node, "width", 0.0, p->vpWidth, iw);
	double h = nsvg__length(p, node, "height", 0.0, p->vpHeight, ih);
	NSVGbitmap* bitmap = (iw > 0 && ih > 0 && iw <= 4096 && ih <= 4096 && w > 0 && h > 0) ? static_cast<NSVGbitmap*>(malloc(sizeof(NSVGbitmap))) : nullptr;
	if (bitmap == nullptr) {
		free(data);
		return;
	}
	bitmap->data = data;
	bitmap->size = size;

	int alignX, alignY, alignType;
	nsvg__parseAspectRatio(nsvg__findAttr(p, node, "preserveAspectRatio"), &alignX, &alignY, &alignType);
	double dw = w, dh = h, dx = x, dy = y;
	if (alignType != NSVG_ALIGN_NONE) {
		const double s = alignType == NSVG_ALIGN_MEET ? nsvg__minf(w / iw, h / ih) : nsvg__maxf(w / iw, h / ih);
		dw = iw * s;
		dh = ih * s;
		dx += nsvg__viewAlign(dw, w, alignX);
		dy += nsvg__viewAlign(dh, h, alignY);
	}
	// bitmap unit square -> document
	double* t = bitmap->xform;
	t[0] = dw; t[1] = 0; t[2] = 0; t[3] = dh; t[4] = dx; t[5] = dy;
	nsvg__xformMultiply(t, p->attr->xform);

	if (alignType == NSVG_ALIGN_MEET)
		nsvg__rectPath(p, dx, dy, dw, dh);
	else
		nsvg__rectPath(p, x, y, w, h);

	NSVGshape* shape = nsvg__addShape(p);
	if (shape == nullptr) {
		free(bitmap->data);
		free(bitmap);
		return;
	}
	nsvg__deletePaint(&shape->fill);
	nsvg__deletePaint(&shape->stroke);
	shape->fill.type = NSVG_PAINT_IMAGE;
	shape->fill.bitmap = bitmap;
	shape->stroke.type = NSVG_PAINT_NONE;
}

/* Rendering the tree into shapes */

static void nsvg__renderNode(NSVGparser* p, int node, const NSVGattrib* parent, int referenced, double useW, double useH);

static void nsvg__renderChildren(NSVGparser* p, int node)
{
	const NSVGattrib* attr = p->attr;
	for (int c = p->nodes[node].child; c >= 0; c = p->nodes[c].next)
		nsvg__renderNode(p, c, attr, 0, -1, -1);
}

// Content of a <symbol> or nested <svg>: a new viewport with its own viewBox.
static void nsvg__renderViewport(NSVGparser* p, int node, double x, double y, double w, double h)
{
	const double saved[4] = { p->vpMinx, p->vpMiny, p->vpWidth, p->vpHeight };
	double vb[4], t[6];

	if (w < 0) w = nsvg__length(p, node, "width", 0.0, p->vpWidth, p->vpWidth);
	if (h < 0) h = nsvg__length(p, node, "height", 0.0, p->vpHeight, p->vpHeight);

	if (nsvg__parseViewBox(nsvg__findAttr(p, node, "viewBox"), vb)) {
		if (!(vb[2] > 0 && vb[3] > 0 && w > 0 && h > 0))
			return;
		int alignX, alignY, alignType;
		nsvg__parseAspectRatio(nsvg__findAttr(p, node, "preserveAspectRatio"), &alignX, &alignY, &alignType);
		double sx = w / vb[2], sy = h / vb[3];
		if (alignType == NSVG_ALIGN_MEET)
			sx = sy = nsvg__minf(sx, sy);
		else if (alignType == NSVG_ALIGN_SLICE)
			sx = sy = nsvg__maxf(sx, sy);
		t[0] = sx; t[1] = 0; t[2] = 0; t[3] = sy;
		t[4] = x - vb[0]*sx + nsvg__viewAlign(vb[2]*sx, w, alignX);
		t[5] = y - vb[1]*sy + nsvg__viewAlign(vb[3]*sy, h, alignY);
		p->vpMinx = vb[0]; p->vpMiny = vb[1]; p->vpWidth = vb[2]; p->vpHeight = vb[3];
	} else {
		nsvg__xformSetTranslation(t, x, y);
		p->vpMinx = 0; p->vpMiny = 0; p->vpWidth = w; p->vpHeight = h;
	}
	nsvg__xformPremultiply(p->attr->xform, t);
	nsvg__renderChildren(p, node);

	p->vpMinx = saved[0]; p->vpMiny = saved[1]; p->vpWidth = saved[2]; p->vpHeight = saved[3];
}

// Does 'shape', including its stroke, stay inside the rectangle 'r'?
static int nsvg__insideRect(const NSVGshape* shape, const double* r)
{
	const double m = shape->stroke.type != NSVG_PAINT_NONE ? shape->strokeWidth * 0.5 * nsvg__maxf(1.5, shape->miterLimit) : 0.0;
	const double e = 1e-6;
	return shape->bounds[0] - m >= r[0] - e && shape->bounds[1] - m >= r[1] - e &&
		   shape->bounds[2] + m <= r[2] + e && shape->bounds[3] + m <= r[3] + e;
}

// Applies a clipPath or mask to the shapes following 'before' (all of them if 'before' is nullptr).
static void nsvg__applyClip(NSVGparser* p, const char* ref, int isMask, NSVGshape* before)
{
	NSVGshape* first = before != nullptr ? before->next : p->image->shapes;
	const int node = nsvg__findId(p, ref);
	if (first == nullptr || node < 0 || p->nodes[node].tag != (isMask ? NSVG_TAG_MASK : NSVG_TAG_CLIPPATH) ||
		p->clipDepth >= NSVG_MAX_CLIP_DEPTH)
		return;

	NSVGattrib content;
	nsvg__initAttrib(&content);
	memcpy(content.xform, p->attr->xform, sizeof content.xform);

	const char* units = nsvg__findAttr(p, node, isMask ? "maskContentUnits" : "clipPathUnits");
	if (units != nullptr && strcmp(units, "objectBoundingBox") == 0) {
		double inv[6], bbox[4], b[4];
		nsvg__xformInverse(inv, p->attr->xform);
		nsvg__getLocalBounds(bbox, first, inv);
		for (NSVGshape* s = first->next; s != nullptr; s = s->next) {
			nsvg__getLocalBounds(b, s, inv);
			bbox[0] = nsvg__minf(bbox[0], b[0]);
			bbox[1] = nsvg__minf(bbox[1], b[1]);
			bbox[2] = nsvg__maxf(bbox[2], b[2]);
			bbox[3] = nsvg__maxf(bbox[3], b[3]);
		}
		double t[6] = { bbox[2] - bbox[0], 0, 0, bbox[3] - bbox[1], bbox[0], bbox[1] };
		nsvg__xformPremultiply(content.xform, t);
	}

	NSVGclip* clip = static_cast<NSVGclip*>(calloc(1, sizeof(NSVGclip)));
	if (clip == nullptr)
		return;
	clip->luminance = static_cast<char>(isMask);

	// render the content into a list of its own
	NSVGshape* shapes = p->image->shapes;
	NSVGshape* tail = p->shapesTail;
	NSVGattrib* saved = p->attr;
	const int inClip = p->inClip;
	p->image->shapes = p->shapesTail = nullptr;
	p->inClip = isMask ? 2 : 1;
	p->clipDepth++;

	NSVGattrib own = content;
	p->attr = &own;
	nsvg__computeStyle(p, node);
	nsvg__renderChildren(p, node);

	clip->shapes = p->image->shapes;
	p->image->shapes = shapes;
	p->shapesTail = tail;
	p->attr = saved;
	p->inClip = inClip;
	p->clipDepth--;

	clip->next = p->image->clips;
	p->image->clips = clip;

	// A single rectangle which contains a shape does not have to be rasterized as a mask.
	const NSVGshape* only = clip->shapes;
	const bool rect = !isMask && only != nullptr && only->next == nullptr && only->clip == nullptr && (only->flags & NSVG_FLAGS_RECT);

	for (NSVGshape* s = first; s != nullptr; s = s->next) {
		if (rect && nsvg__insideRect(s, only->bounds))
			continue;
		if (s->clip == nullptr) {
			s->clip = clip;
		} else {
			NSVGclip* c = s->clip;
			while (c != clip && c->parent != nullptr)
				c = c->parent;
			if (c != clip)
				c->parent = clip;
		}
	}
}

static void nsvg__renderUse(NSVGparser* p, int node)
{
	const char* href = nsvg__findHref(p, node);
	if (href == nullptr || *href != '#')
		return;
	const int target = nsvg__findId(p, href + 1);
	if (target < 0)
		return;

	double t[6];
	nsvg__xformSetTranslation(t, nsvg__lengthX(p, node, "x"), nsvg__lengthY(p, node, "y"));
	nsvg__xformPremultiply(p->attr->xform, t);
	nsvg__renderNode(p, target, p->attr, 1,
					 nsvg__length(p, node, "width", 0.0, p->vpWidth, -1.0),
					 nsvg__length(p, node, "height", 0.0, p->vpHeight, -1.0));
}

static void nsvg__renderNode(NSVGparser* p, int node, const NSVGattrib* parent, int referenced, double useW, double useH)
{
	const int tag = p->nodes[node].tag;
	if (tag >= NSVG_TAG_SYMBOL && !(tag == NSVG_TAG_SYMBOL && referenced))
		return;
	if (p->depth >= NSVG_MAX_DEPTH || p->visits >= NSVG_MAX_VISITS)
		return;

	NSVGattrib attr = *parent;
	NSVGattrib* saved = p->attr;
	p->attr = &attr;
	p->depth++;
	p->visits++;

	nsvg__computeStyle(p, node);
	if (attr.display) {
		NSVGshape* before = p->image->shapes != nullptr ? p->shapesTail : nullptr;

		switch (tag) {
			case NSVG_TAG_PATH: {
				const char* d = nsvg__findAttr(p, node, "d");
				if (d != nullptr) {
					nsvg__parsePathData(p, d);
					nsvg__addShape(p);
				}
				break;
			}
			case NSVG_TAG_RECT:		nsvg__parseRect(p, node); break;
			case NSVG_TAG_CIRCLE:	nsvg__parseEllipse(p, node, true); break;
			case NSVG_TAG_ELLIPSE:	nsvg__parseEllipse(p, node, false); break;
			case NSVG_TAG_LINE:		nsvg__parseLine(p, node); break;
			case NSVG_TAG_POLYLINE:	nsvg__parsePoly(p, node, 0); break;
			case NSVG_TAG_POLYGON:	nsvg__parsePoly(p, node, 1); break;
			case NSVG_TAG_IMAGE:	nsvg__parseImage(p, node); break;
			case NSVG_TAG_USE:		nsvg__renderUse(p, node); break;
			case NSVG_TAG_SYMBOL:	nsvg__renderViewport(p, node, 0, 0, useW, useH); break;
			case NSVG_TAG_SVG:
				nsvg__renderViewport(p, node, nsvg__lengthX(p, node, "x"), nsvg__lengthY(p, node, "y"), useW, useH);
				break;
			case NSVG_TAG_SWITCH:
				// the first alternative we are able to render
				for (int c = p->nodes[node].child; c >= 0; c = p->nodes[c].next) {
					if (p->nodes[c].tag < NSVG_TAG_SYMBOL && nsvg__findAttr(p, c, "requiredExtensions") == nullptr) {
						nsvg__renderNode(p, c, &attr, 0, -1, -1);
						break;
					}
				}
				break;
			default:
				nsvg__renderChildren(p, node);
				break;
		}

		if (attr.clipRef[0])
			nsvg__applyClip(p, attr.clipRef, 0, before);
		if (attr.maskRef[0])
			nsvg__applyClip(p, attr.maskRef, 1, before);
	}

	p->depth--;
	p->attr = saved;
}

// The outermost <svg> defines the size of the image.
static void nsvg__renderRoot(NSVGparser* p, int node)
{
	NSVGattrib attr;
	nsvg__initAttrib(&attr);
	p->attr = &attr;

	const char* v;
	double vb[4];
	if ((v = nsvg__findAttr(p, node, "width")) != nullptr)
		p->image->width = nsvg__parseCoordinate(p, v, 0.0, 0.0);
	if ((v = nsvg__findAttr(p, node, "height")) != nullptr)
		p->image->height = nsvg__parseCoordinate(p, v, 0.0, 0.0);
	if (nsvg__parseViewBox(nsvg__findAttr(p, node, "viewBox"), vb)) {
		p->viewMinx = vb[0];
		p->viewMiny = vb[1];
		p->viewWidth = vb[2];
		p->viewHeight = vb[3];
	}
	nsvg__parseAspectRatio(nsvg__findAttr(p, node, "preserveAspectRatio"), &p->alignX, &p->alignY, &p->alignType);

	p->vpMinx = p->viewMinx;
	p->vpMiny = p->viewMiny;
	p->vpWidth = p->viewWidth > 0 ? p->viewWidth : p->image->width;
	p->vpHeight = p->viewHeight > 0 ? p->viewHeight : p->image->height;

	nsvg__computeStyle(p, node);
	if (attr.display) {
		nsvg__renderChildren(p, node);
		if (attr.clipRef[0])
			nsvg__applyClip(p, attr.clipRef, 0, nullptr);
	}
	p->attr = nullptr;
}

static void nsvg__imageBounds(NSVGparser* p, double* bounds)
{
	NSVGshape* shape;
	shape = p->image->shapes;
	if (shape == nullptr) {
		bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0.0;
		return;
	}
	bounds[0] = shape->bounds[0];
	bounds[1] = shape->bounds[1];
	bounds[2] = shape->bounds[2];
	bounds[3] = shape->bounds[3];
	for (shape = shape->next; shape != nullptr; shape = shape->next) {
		bounds[0] = nsvg__minf(bounds[0], shape->bounds[0]);
		bounds[1] = nsvg__minf(bounds[1], shape->bounds[1]);
		bounds[2] = nsvg__maxf(bounds[2], shape->bounds[2]);
		bounds[3] = nsvg__maxf(bounds[3], shape->bounds[3]);
	}
}

static void nsvg__scaleGradient(NSVGgradient* grad, double tx, double ty, double sx, double sy)
{
	double t[6];
	nsvg__xformSetTranslation(t, tx, ty);
	nsvg__xformMultiply (grad->xform, t);

	nsvg__xformSetScale(t, sx, sy);
	nsvg__xformMultiply (grad->xform, t);
}

static void nsvg__scalePaint(NSVGpaint* paint, double tx, double ty, double sx, double sy)
{
	double* xform;
	double t[6];
	if (paint->type == NSVG_PAINT_LINEAR_GRADIENT || paint->type == NSVG_PAINT_RADIAL_GRADIENT) {
		nsvg__scaleGradient(paint->gradient, tx, ty, sx, sy);
		xform = paint->gradient->xform;
	} else if (paint->type == NSVG_PAINT_IMAGE) {
		xform = paint->bitmap->xform;
		nsvg__xformSetTranslation(t, tx, ty);
		nsvg__xformMultiply(xform, t);
		nsvg__xformSetScale(t, sx, sy);
		nsvg__xformMultiply(xform, t);
	} else
		return;
	// the rasterizer needs the mapping from the image back into paint space
	memcpy(t, xform, sizeof t);
	nsvg__xformInverse(xform, t);
}

static void nsvg__scaleShapes(NSVGshape* shape, double tx, double ty, double sx, double sy)
{
	NSVGpath* path;
	const double avgs = (sx+sy) / 2.0;
	int i;

	for (; shape != nullptr; shape = shape->next) {
		shape->bounds[0] = (shape->bounds[0] + tx) * sx;
		shape->bounds[1] = (shape->bounds[1] + ty) * sy;
		shape->bounds[2] = (shape->bounds[2] + tx) * sx;
		shape->bounds[3] = (shape->bounds[3] + ty) * sy;
		for (path = shape->paths; path != nullptr; path = path->next) {
			path->bounds[0] = (path->bounds[0] + tx) * sx;
			path->bounds[1] = (path->bounds[1] + ty) * sy;
			path->bounds[2] = (path->bounds[2] + tx) * sx;
			path->bounds[3] = (path->bounds[3] + ty) * sy;
			for (i = 0; i < path->npts; i++) {
				double* pt = &path->pts[i*2];
				pt[0] = (pt[0] + tx) * sx;
				pt[1] = (pt[1] + ty) * sy;
			}
		}
		nsvg__scalePaint(&shape->fill, tx, ty, sx, sy);
		nsvg__scalePaint(&shape->stroke, tx, ty, sx, sy);

		shape->strokeWidth *= avgs;
		shape->strokeDashOffset *= avgs;
		for (i = 0; i < shape->strokeDashCount; i++)
			shape->strokeDashArray[i] *= avgs;
	}
}

static void nsvg__scaleToViewbox(NSVGparser* p, const char* units)
{
	double tx, ty, sx, sy, us, bounds[4];

	// Guess image size if not set completely.
	nsvg__imageBounds(p, bounds);

	if (!(p->viewWidth > 0)) {
		if (p->image->width > 0) {
			p->viewWidth = p->image->width;
		} else {
			p->viewMinx = bounds[0];
			p->viewWidth = bounds[2] - bounds[0];
		}
	}
	if (!(p->viewHeight > 0)) {
		if (p->image->height > 0) {
			p->viewHeight = p->image->height;
		} else {
			p->viewMiny = bounds[1];
			p->viewHeight = bounds[3] - bounds[1];
		}
	}
	if (!(p->image->width > 0))
		p->image->width = p->viewWidth;
	if (!(p->image->height > 0))
		p->image->height = p->viewHeight;

	tx = -p->viewMinx;
	ty = -p->viewMiny;
	sx = p->viewWidth > 0 ? p->image->width / p->viewWidth : 0;
	sy = p->viewHeight > 0 ? p->image->height / p->viewHeight : 0;
	// Unit scaling
	us = 1.0 / nsvg__convertToPixels(p, nsvg__coord(1.0, nsvg__parseUnits(units)), 0.0, 1.0);

	// Fix aspect ratio
	if (p->alignType != NSVG_ALIGN_NONE && sx > 0 && sy > 0) {
		sx = sy = p->alignType == NSVG_ALIGN_MEET ? nsvg__minf(sx, sy) : nsvg__maxf(sx, sy);
		tx += nsvg__viewAlign(p->viewWidth*sx, p->image->width, p->alignX) / sx;
		ty += nsvg__viewAlign(p->viewHeight*sy, p->image->height, p->alignY) / sy;
	}

	// Transform
	sx *= us;
	sy *= us;
	nsvg__scaleShapes(p->image->shapes, tx, ty, sx, sy);
	for (NSVGclip* clip = p->image->clips; clip != nullptr; clip = clip->next)
		nsvg__scaleShapes(clip->shapes, tx, ty, sx, sy);
}

NSVGimage* nsvgParse(char* input, const char* units, double dpi)
{
	NSVGparser p;
	p.attr = nullptr;
	p.pts = nullptr;
	p.npts = p.cpts = 0;
	p.plist = nullptr;
	p.shapesTail = nullptr;
	p.viewMinx = p.viewMiny = p.viewWidth = p.viewHeight = 0;
	p.vpMinx = p.vpMiny = p.vpWidth = p.vpHeight = 0;
	p.alignX = p.alignY = NSVG_ALIGN_MID;
	p.alignType = NSVG_ALIGN_MEET;
	p.dpi = dpi;
	p.depth = p.clipDepth = p.inClip = p.visits = 0;
	p.image = static_cast<NSVGimage*>(calloc(1, sizeof(NSVGimage)));
	if (p.image == nullptr)
		return nullptr;

	nsvg__parseXML(&p, input);
	nsvg__parseCSS(&p);

	// top level nodes are linked through 'next', starting with the first one
	for (int n = p.nodes.empty() ? -1 : 0; n >= 0; n = p.nodes[n].next) {
		if (p.nodes[n].tag == NSVG_TAG_SVG) {
			nsvg__renderRoot(&p, n);
			break;
		}
	}

	// Scale to viewBox
	nsvg__scaleToViewbox(&p, units);

	free(p.pts);
	return p.image;
}

NSVGimage* nsvgParseFromFile(const char* filename, const char* units, double dpi)
{
	long size;
	char* data = nullptr;
	NSVGimage* image = nullptr;

	FILE* fp = fopen(filename, "rb");
	if (!fp) return nullptr;
	if (fseek(fp, 0, SEEK_END) != 0) goto done;
	size = ftell(fp);
	if (size < 0 || size > NSVG_MAX_FILE) goto done;
	fseek(fp, 0, SEEK_SET);
	data = static_cast<char*>(malloc(size+1));
	if (data == nullptr) goto done;
	if (fread(data, 1, size, fp) != static_cast<size_t>(size)) goto done;
	data[size] = '\0';	// Must be null terminated.
	image = nsvgParse(data, units, dpi);

done:
	fclose(fp);
	free(data);
	return image;
}

NSVGpath* nsvgDuplicatePath(NSVGpath* p)
{
	NSVGpath* res = nullptr;

	if (p == nullptr)
		return nullptr;

	res = static_cast<NSVGpath*>(malloc(sizeof(NSVGpath)));
	if (res == nullptr) goto error;
	memset(res, 0, sizeof(NSVGpath));

	res->pts = static_cast<double*>(malloc(p->npts*2*sizeof(double)));
	if (res->pts == nullptr) goto error;
	memcpy(res->pts, p->pts, p->npts * sizeof(double) * 2);
	res->npts = p->npts;

	memcpy(res->bounds, p->bounds, sizeof(p->bounds));

	res->closed = p->closed;

	return res;

error:
	if (res != nullptr) {
		free(res->pts);
		free(res);
	}
	return nullptr;
}

void nsvgDelete(NSVGimage* image)
{
	if (image == nullptr) return;
	nsvg__deleteShapes(image->shapes);
	for (NSVGclip* clip = image->clips; clip != nullptr; ) {
		NSVGclip* next = clip->next;
		nsvg__deleteShapes(clip->shapes);
		free(clip);
		clip = next;
	}
	free(image);
}

#endif
