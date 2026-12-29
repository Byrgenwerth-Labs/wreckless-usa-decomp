#include "nu2.h"

#define PLANE_EPSILON 0.0001f

/* Project onto the plane perpendicular to the largest normal component. */
int NuPtInPoly(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *normal)
{
    float x = NuFabs(normal->x);
    float y = NuFabs(normal->y);
    float z = NuFabs(normal->z);
    int inside;

    if (x > y) {
        if (x > z) {
            if (normal->x <= 0.0f)
                inside = NuPtInPolyYZ(p, a, b, c);
            else
                inside = NuPtInPolyZY(p, a, b, c);
        } else {
            if (normal->z <= 0.0f)
                inside = NuPtInPolyXY(p, a, b, c);
            else
                inside = NuPtInPolyYX(p, a, b, c);
        }
    } else {
        if (y > z) {
            if (normal->y <= 0.0f)
                inside = NuPtInPolyZX(p, a, b, c);
            else
                inside = NuPtInPolyXZ(p, a, b, c);
        } else {
            if (normal->z <= 0.0f)
                inside = NuPtInPolyXY(p, a, b, c);
            else
                inside = NuPtInPolyYX(p, a, b, c);
        }
    }
    return inside;
}

/* Find a point and direction on the intersection of two planes. */
int NuPlnPlnIntersect(NUPLANE *p, NUPLANE *q, NUVEC *point, NUVEC *dir)
{
    NUVEC cross;

    cross.y = p->c * q->a - p->a * q->c;
    cross.z = p->a * q->b - p->b * q->a;
    cross.x = p->b * q->c - p->c * q->b;
    NuVecNorm(&cross, &cross);
    *dir = cross;
    cross.x = NuFabs(cross.x);
    cross.y = NuFabs(cross.y);
    cross.z = NuFabs(cross.z);

    if (cross.z >= cross.x && cross.z >= cross.y) {
        if (NuFabs(q->a) < PLANE_EPSILON) {
            point->y = (p->d * q->a / p->a - q->d) / (-q->a * p->b / p->a + q->b);
            point->x = (-p->d - p->b * point->y) / p->a;
            point->z = 0.0f;
        } else {
            point->y = (q->d * p->a / q->a - p->d) / (-p->a * q->b / q->a + p->b);
            point->x = (-q->d - q->b * point->y) / q->a;
            point->z = 0.0f;
        }
    } else if (cross.y >= cross.x && cross.y >= cross.z) {
        if (NuFabs(q->a) < PLANE_EPSILON) {
            point->z = (p->d * q->a / p->a - q->d) / (-q->a * p->c / p->a + q->c);
            point->x = (-p->d - p->c * point->z) / p->a;
            point->y = 0.0f;
        } else {
            point->z = (q->d * p->a / q->a - p->d) / (-p->a * q->c / q->a + p->c);
            point->x = (-q->d - q->c * point->z) / q->a;
            point->y = 0.0f;
        }
    } else {
        if (NuFabs(q->b) < PLANE_EPSILON) {
            point->z = (p->d * q->b / p->b - q->d) / (-q->b * p->c / p->b + q->c);
            point->y = (-p->d - p->c * point->z) / p->b;
            point->x = 0.0f;
        } else {
            point->z = (q->d * p->b / q->b - p->d) / (-p->b * q->c / q->b + p->c);
            point->y = (-q->d - q->c * point->z) / q->b;
            point->x = 0.0f;
        }
    }

    if (p->a * point->x + p->b * point->y + p->c * point->z + p->d > PLANE_EPSILON ||
        q->a * point->x + q->b * point->y + q->c * point->z + q->d > PLANE_EPSILON)
        NuErrorProlog("..\\nu2.ps2\\numath\\nuplane.c", 430)("Plane intersection test suspect.");
    return 0;
}

/* Construct the plane through three points. */
void NuPlnEqn(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *c)
{
    NUVEC ab, ac, normal;

    NuVecSub(&ab, b, a);
    NuVecSub(&ac, c, a);
    NuVecCross(&normal, &ab, &ac);
    NuVecNorm((NUVEC *)plane, &normal);
    plane->d = -(plane->a * a->x + plane->b * a->y + plane->c * a->z);
}

/* Construct a plane from a point and its normal. */
void NuPlnEqnPn(NUPLANE *plane, NUVEC *p, NUVEC *normal)
{
    plane->a = normal->x;
    plane->b = normal->y;
    plane->c = normal->z;
    plane->d = -(plane->a * p->x + plane->b * p->y + plane->c * p->z);
}

/* Evaluate the signed plane equation at p. */
float NuPlnDist(NUPLANE *plane, NUVEC *p)
{
    return NuVecDot(p, (NUVEC *)plane) + plane->d;
}

/* Return the signed distance of the nearest endpoint, or zero for a crossing. */
float NuPlnDist2(NUPLANE *plane, NUVEC *a, NUVEC *b)
{
    float da = NuPlnDist(plane, a);
    float db = NuPlnDist(plane, b);

    if (da < 0.0f && db < 0.0f)
        return da > db ? da : db;
    if (da > 0.0f && db > 0.0f)
        return da < db ? da : db;
    return 0.0f;
}

/* Intersect a segment with a plane if the endpoints have different signs. */
int NuPlnLine(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *hit)
{
    float da = NuPlnDist(plane, a);
    float db = NuPlnDist(plane, b);
    NUVEC dir;

    if (NuFsign(da) == NuFsign(db))
        return 0;
    NuVecSub(&dir, b, a);
    NuVecScale(hit, &dir, -da / (db - da));
    NuVecAdd(hit, hit, a);
    return 1;
}

/* Test a segment against a triangle and optionally measure the hit distance. */
int NuPlnLine2(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *c,
               NUVEC *start, NUVEC *end, NUVEC *hit, float *distance, float *fraction)
{
    NUVEC offset, dir;
    float length;

    if (NuPlnLine(plane, start, end, hit) && NuPtInPoly(hit, a, b, c, (NUVEC *)plane)) {
        if (distance || fraction) {
            NuVecSub(&offset, hit, start);
            length = NuVecMag(&offset);
            if (distance)
                *distance = length;
            if (fraction) {
                NuVecSub(&dir, end, start);
                *fraction = length / NuVecMag(&dir);
            }
        }
        return 1;
    }
    return 0;
}

/* Normalize the line direction in place and return the distance to the plane. */
float NuPlnLine3(NUPLANE *plane, NUVEC *start, NUVEC *dir, NUVEC *hit)
{
    float distance, dot;

    NuVecNorm(dir, dir);
    dot = dir->x * plane->a + dir->y * plane->b + dir->z * plane->c;
    distance = ((plane->a * -plane->d - start->x) * plane->a +
                (plane->b * -plane->d - start->y) * plane->b +
                (plane->c * -plane->d - start->z) * plane->c) / dot;
    hit->x = start->x + distance * dir->x;
    hit->y = start->y + distance * dir->y;
    hit->z = start->z + distance * dir->z;
    return distance;
}

/* Test a clockwise triangle in the XY projection. */
int NuPtInPolyXY(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->x - a->x) * (p->y - b->y) - (p->x - b->x) * (b->y - a->y) <= 0.0f &&
        (c->x - b->x) * (p->y - c->y) - (p->x - c->x) * (c->y - b->y) <= 0.0f &&
        (a->x - c->x) * (p->y - a->y) - (p->x - a->x) * (a->y - c->y) <= 0.0f &&
        !(a->x == b->x && a->y == b->y) &&
        !(a->x == c->x && a->y == c->y) &&
        !(b->x == c->x && b->y == c->y))
        return 1;
    return 0;
}

/* Test a clockwise triangle in the YX projection. */
int NuPtInPolyYX(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->y - a->y) * (p->x - b->x) - (p->y - b->y) * (b->x - a->x) <= 0.0f &&
        (c->y - b->y) * (p->x - c->x) - (p->y - c->y) * (c->x - b->x) <= 0.0f &&
        (a->y - c->y) * (p->x - a->x) - (p->y - a->y) * (a->x - c->x) <= 0.0f &&
        !(a->y == b->y && a->x == b->x) &&
        !(a->y == c->y && a->x == c->x) &&
        !(b->y == c->y && b->x == c->x))
        return 1;
    return 0;
}

/* Test a clockwise triangle in the XZ projection. */
int NuPtInPolyXZ(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->x - a->x) * (p->z - b->z) - (p->x - b->x) * (b->z - a->z) <= 0.0f &&
        (c->x - b->x) * (p->z - c->z) - (p->x - c->x) * (c->z - b->z) <= 0.0f &&
        (a->x - c->x) * (p->z - a->z) - (p->x - a->x) * (a->z - c->z) <= 0.0f &&
        !(a->x == b->x && a->z == b->z) &&
        !(a->x == c->x && a->z == c->z) &&
        !(b->x == c->x && b->z == c->z))
        return 1;
    return 0;
}

/* Test a clockwise triangle in the ZX projection. */
int NuPtInPolyZX(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->z - a->z) * (p->x - b->x) - (p->z - b->z) * (b->x - a->x) <= 0.0f &&
        (c->z - b->z) * (p->x - c->x) - (p->z - c->z) * (c->x - b->x) <= 0.0f &&
        (a->z - c->z) * (p->x - a->x) - (p->z - a->z) * (a->x - c->x) <= 0.0f &&
        !(a->z == b->z && a->x == b->x) &&
        !(a->z == c->z && a->x == c->x) &&
        !(b->z == c->z && b->x == c->x))
        return 1;
    return 0;
}

/* Test a clockwise triangle in the YZ projection. */
int NuPtInPolyYZ(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->y - a->y) * (p->z - b->z) - (p->y - b->y) * (b->z - a->z) <= 0.0f &&
        (c->y - b->y) * (p->z - c->z) - (p->y - c->y) * (c->z - b->z) <= 0.0f &&
        (a->y - c->y) * (p->z - a->z) - (p->y - a->y) * (a->z - c->z) <= 0.0f &&
        !(a->y == b->y && a->z == b->z) &&
        !(a->y == c->y && a->z == c->z) &&
        !(b->y == c->y && b->z == c->z))
        return 1;
    return 0;
}

/* Test a clockwise triangle in the ZY projection. */
int NuPtInPolyZY(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c)
{
    if ((b->z - a->z) * (p->y - b->y) - (p->z - b->z) * (b->y - a->y) <= 0.0f &&
        (c->z - b->z) * (p->y - c->y) - (p->z - c->z) * (c->y - b->y) <= 0.0f &&
        (a->z - c->z) * (p->y - a->y) - (p->z - a->z) * (a->y - c->y) <= 0.0f &&
        !(a->z == b->z && a->y == b->y) &&
        !(a->z == c->z && a->y == c->y) &&
        !(b->z == c->z && b->y == c->y))
        return 1;
    return 0;
}

/* Project onto a segment and measure the squared separation. */
static inline float SegmentDistSqr(NUVEC *a, NUVEC *b, NUVEC *p)
{
    NUVEC dir, offset, point, delta;
    float length, along;

    NuVecSub(&dir, b, a);
    length = NuVecMag(&dir);
    NuVecScale(&dir, &dir, 1.0f / length);
    NuVecSub(&offset, p, a);
    along = NuVecDot(&dir, &offset);
    if (along <= 0.0f) {
        point = *a;
    } else if (along >= length) {
        point = *b;
    } else {
        NuVecScale(&point, &dir, along);
        NuVecAdd(&point, &point, a);
    }
    return NuVecDistSqr(&point, p, &delta);
}

/* Measure squared distance to the segment. */
float NuLineToPointDistSqr(NUVEC *a, NUVEC *b, NUVEC *p)
{
    return SegmentDistSqr(a, b, p);
}

/* Measure squared distance to the segment and optionally save the closest point. */
float NuLineToPointDistSqrEx(NUVEC *a, NUVEC *b, NUVEC *p, NUVEC *closest)
{
    NUVEC dir, offset, point, delta;
    float length, along;
    float distance;

    NuVecSub(&dir, b, a);
    length = NuVecMag(&dir);
    NuVecScale(&dir, &dir, 1.0f / length);
    NuVecSub(&offset, p, a);
    along = NuVecDot(&dir, &offset);
    if (along <= 0.0f) {
        point = *a;
    } else if (along >= length) {
        point = *b;
    } else {
        NuVecScale(&point, &dir, along);
        NuVecAdd(&point, &point, a);
    }
    distance = NuVecDistSqr(&point, p, &delta);
    if (closest)
        *closest = point;
    return distance;
}

/* Set one bit for each face that the point is on or beyond. */
int NuPointRelToBoundingBox(NUVEC *p, NUVEC *max, NUVEC *min)
{
    int flags = 0;

    if (p->x >= max->x)
        flags |= NU_BOX_RIGHT;
    else if (p->x <= min->x)
        flags |= NU_BOX_LEFT;
    if (p->y >= max->y)
        flags |= NU_BOX_TOP;
    else if (p->y <= min->y)
        flags |= NU_BOX_BOTTOM;
    if (p->z >= max->z)
        flags |= NU_BOX_FRONT;
    else if (p->z <= min->z)
        flags |= NU_BOX_BACK;
    return flags;
}

/* Intersect a line with a plane of constant x, defaulting to zero. */
void NuClipXPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane)
{
    float delta;

    if (plane)
        d->x = *plane;
    else
        d->x = 0.0f;
    delta = d->x - p->x;
    d->y = p->y + delta * dir->y / dir->x;
    d->z = p->z + delta * dir->z / dir->x;
}

/* Intersect a line with a plane of constant y, defaulting to zero. */
void NuClipYPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane)
{
    float delta;

    if (plane)
        d->y = *plane;
    else
        d->y = 0.0f;
    delta = d->y - p->y;
    d->x = p->x + delta * dir->x / dir->y;
    d->z = p->z + delta * dir->z / dir->y;
}

/* Intersect a line with a plane of constant z, defaulting to zero. */
void NuClipZPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane)
{
    float delta;

    if (plane)
        d->z = *plane;
    else
        d->z = 0.0f;
    delta = d->z - p->z;
    d->x = p->x + delta * dir->x / dir->z;
    d->y = p->y + delta * dir->y / dir->z;
}
