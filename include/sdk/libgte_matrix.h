#ifndef SDK_LIBGTE_MATRIX_H
#define SDK_LIBGTE_MATRIX_H

/* Psy-Q rotation matrix: the translation words begin at offset 0x14. */
typedef struct MATRIX {
    short m[3][3];
    int t[3];
} MATRIX;

/* Psy-Q long vector: the translation and scale argument of TransMatrix and ScaleMatrix. */
typedef struct VECTOR {
    int vx;
    int vy;
    int vz;
    int pad;
} VECTOR;

/* Psy-Q short vector: the rotation angles of RotMatrix and the vertices of RotTransPers and RotAverage4. */
typedef struct SVECTOR {
    short vx;
    short vy;
    short vz;
    short pad;
} SVECTOR;

/* Psy-Q short pair: a projected screen point (RotTransPers, RotTransPersN), or a flat direction for ratan2. */
typedef struct DVECTOR {
    short vx;
    short vy;
} DVECTOR;

/* Psy-Q colour vector: red, green, blue and GPU code bytes (NormalColorCol). */
typedef struct CVECTOR {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char cd;
} CVECTOR;

void PopMatrix(void);
int rsin(int);
void RotTransSV(struct SVECTOR *, struct SVECTOR *, int *);

/* Word count and translation indexes for a MATRIX stored as an array of s32. */
enum GteMatrixWord {
    GTE_MATRIX_TX_WORD = 5, /* Clear the X translation before rotating local vertices */
    GTE_MATRIX_TY_WORD = 6, /* Clear the Y translation before rotating local vertices */
    GTE_MATRIX_TZ_WORD = 7, /* Clear the Z translation before rotating local vertices */
    GTE_MATRIX_WORDS = 8, /* Reserve the rotation matrix, alignment padding and three translation words */
};

#endif
