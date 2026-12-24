#ifndef PORT
#include <vector>               // first: it declares operator new[] and delete[]
#endif
#include "U2DFractal.h"

U2DFractal::U2DFractal(U32 squareDimension)
{
    mSquareDimension = squareDimension;
    mValues = new float *[squareDimension];
    for (U32 i = 0; i < squareDimension; i++)
        mValues[i] = new float[squareDimension];
}

U2DFractal::U2DFractal(U32 squareDimension, float initialValue, float roughness, U32 seed)
{
    mSquareDimension = squareDimension;
    mValues = new float *[squareDimension];
    for (U32 i = 0; i < squareDimension; i++)
        mValues[i] = new float[squareDimension];
    ComputeFractal(initialValue, roughness, seed);
}

U2DFractal::~U2DFractal()
{
    for (U32 i = 0; i < mSquareDimension; i++)
        delete[] mValues[i];
    delete[] mValues;
}

void U2DFractal::ComputeFractal(float initialValue, float roughness, U32 seed)
{
    URandom random;
    random.SetSeed(seed);
    mValues[0][0] = initialValue;
    U32 step = mSquareDimension;
    float dimension = (float)step;
    while (step > 1) {
        float scale = (float)step / dimension;
        U32 y;
        // the middle of each square
        for (y = 0; y < mSquareDimension; y += step) {
            for (U32 x = 0; x < mSquareDimension; x += step) {
                U32 half = step / 2;
                U32 nextX = (x + step) % mSquareDimension;
                U32 nextY = (y + step) % mSquareDimension;
                float average = (mValues[x][y] + mValues[nextX][y] + mValues[x][nextY] + mValues[nextX][nextY]) * 0.25f;
                mValues[x + half][y + half] =
                    GenerateFractalValue(random, roughness, scale, average, x + half, y + half);
            }
        }
        // and the middle of two of its sides
        for (y = 0; y < mSquareDimension; y += step) {
            for (U32 x = 0; x < mSquareDimension; x += step) {
                U32 half = step / 2;
                U32 nextX = (x + step) % mSquareDimension;
                U32 previousX = (x - half) % mSquareDimension;
                U32 nextY = (y + step) % mSquareDimension;
                float average = (mValues[previousX][y + half] + mValues[x][nextY] + mValues[x + half][y + half]
                                 + mValues[x][y]) * 0.25f;
                mValues[x][y + half] = GenerateFractalValue(random, roughness, scale, average, x, y + half);

                U32 previousY = (y - half) % mSquareDimension;
                average = (mValues[x + half][previousY] + mValues[nextX][y] + mValues[x][y]
                           + mValues[x + half][y + half]) * 0.25f;
                mValues[x + half][y] = GenerateFractalValue(random, roughness, scale, average, x + half, y);
            }
        }
        step /= 2;
    }
}

float U2DFractal::GenerateFractalValue(URandom &random, float roughness, float scale, float average, U32, U32)
{
    float value = (roughness - random.Generate() * (2.0f * roughness)) * scale + average;
    return (value > 0.0f ? value : 0.0f) < 1.0f ? (value > 0.0f ? value : 0.0f) : 1.0f;
}
