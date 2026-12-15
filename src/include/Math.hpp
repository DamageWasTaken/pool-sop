#pragma once

#include <iostream>

struct Matrix3x3f
{
	Matrix3x3f()
	:m11(0.0f), m12(0.0f), m13(0.0f),
	m21(0.0f), m22(0.0f), m23(0.0f),
	m31(0.0f), m32(0.0f), m33(0.0f)
	{}

	Matrix3x3f(float p_m11, float p_m12, float p_m13,
				float p_m21, float p_m22, float p_m23,
				float p_m31, float p_m32, float p_m33)
	:m11(p_m11), m12(p_m12), m13(p_m13),
	 m21(p_m21), m22(p_m22), m23(p_m23),
	 m31(p_m31), m32(p_m32), m33(p_m33)
	{}

	void print()
	{
		std::cout << "{" << std::endl;
		std::cout << "  {" << m11 << ", " << m12 << ", " << m13 << "}," << std::endl;
		std::cout << "  {" << m21 << ", " << m22 << ", " << m23 << "}," << std::endl;
		std::cout << "  {" << m31 << ", " << m32 << ", " << m33 << "}"  << std::endl;
		std::cout << "}"  << std::endl;
	}

	float m11, m12, m13;
	float m21, m22, m23;
	float m31, m32, m33;
};

struct Vector3f
{
	Vector3f()
	:x(0.0f), y(0.0f), z(0.0f)
	{}

	Vector3f(float p_x, float p_y, float p_z)
	:x(p_x), y(p_y), z(p_z)
	{}

	void print()
	{
		std::cout << "{" << x << ", " << y << ", " << z << "}" << std::endl;
	}

	float x, y, z;
};

struct Vector2f
{
	Vector2f()
	:x(0.0f), y(0.0f)
	{}

	Vector2f(float p_x, float p_y)
	:x(p_x), y(p_y)
	{}

	void print()
	{
		std::cout << "{" << x << ", " << y << "}" << std::endl;
	}

	float x, y;
};

struct Vector2
{
	Vector2()
	:x(0), y(0)
	{}

	Vector2(int p_x, int p_y)
	:x(p_x), y(p_y)
	{}

	void print()
	{
		std::cout << "{" << x << ", " << y << "}" << std::endl;
	}

	int x, y;
};

struct Edge{
    Edge()
    :start(Vector2f()), end(Vector2f())
    {}

    Edge(Vector2f v1, Vector2f v2)
	:start(v1), end(v2)
	{}

	void print()
	{
        std::cout << "start:";
        start.print();
        std::cout << "end:";
		end.print();
	}

    bool operator==(Edge other_edge){
        return start.x == other_edge.start.x && start.y == other_edge.start.y
                    && end.x == other_edge.end.x   && end.y == other_edge.end.y;
    }

    bool operator!=(Edge other_edge){
        return !(*this == other_edge);
    }

	Vector2f start, end;
};

Vector3f crossVector3f(Vector3f v1, Vector3f v2);

Vector3f unitVector3f(Vector3f v1);

Vector3f tableRotateVector3f(Vector3f v1, float degrees);

float lengthVector3f(Vector3f v1);

Vector2f rotateVector2f(Vector2f v1, float degrees);

Vector2f anticlockwiseVector2f(Vector2f v1);

Vector2f clockwiseVector2f(Vector2f v1);

Vector2f flipVector2f(Vector2f v1);

Vector2f projectVector2f(Vector2f v1, Vector2f v2);

Vector2f resizeVector2f(Vector2f v1, float size);

Vector2f addVector2f(Vector2f v1, Vector2f v2);

Vector2f subtractVector2f(Vector2f v1, Vector2f v2);

Vector2f scaleVector2f(Vector2f v1, float scaler);

Vector2f normalizeVector2f(Vector2f v1);

float lengthVector2f(Vector2f v1);

float dotVector2f(Vector2f v1, Vector2f v2);

float dotVector2f(Vector2f v1, Vector2f v2);

float angleBetweenVector2f(Vector2f v1, Vector2f v2);

float crossVector2f(Vector2f v1, Vector2f v2);

bool edgeCollision(Edge edge1, Edge edge2);
