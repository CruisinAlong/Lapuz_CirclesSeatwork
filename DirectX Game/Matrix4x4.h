#pragma once
#include "Vector3D.h"
#include <memory>
#include <cmath>
#include <cstring>

class Matrix4x4
{
public:
	Matrix4x4() {
		SetIdentity();
	}

	void SetIdentity() {
		::memset(m_mat, 0, sizeof(float) * 16);
		m_mat[0][0] = 1.0f;
		m_mat[1][1] = 1.0f;
		m_mat[2][2] = 1.0f;
		m_mat[3][3] = 1.0f;
	}

	void SetTranslation(const Vector3D& translation) {
		SetIdentity();
		m_mat[3][0] = translation.m_x;
		m_mat[3][1] = translation.m_y;
		m_mat[3][2] = translation.m_z;
	}

	void SetScale(const Vector3D& scale) {
		SetIdentity();
		m_mat[0][0] = scale.m_x;
		m_mat[1][1] = scale.m_y;
		m_mat[2][2] = scale.m_z;
	}

	void SetRotationX(float angle)
	{
		SetIdentity();
		float c = std::cosf(angle);
		float s = std::sinf(angle);
		m_mat[1][1] = c;  m_mat[1][2] = s;
		m_mat[2][1] = -s; m_mat[2][2] = c;
	}

	void SetRotationY(float angle)
	{
		SetIdentity();
		float c = std::cosf(angle);
		float s = std::sinf(angle);
		m_mat[0][0] = c;  m_mat[0][2] = -s;
		m_mat[2][0] = s;  m_mat[2][2] = c;
	}

	void SetRotationZ(float angle)
	{
		SetIdentity();
		float c = std::cosf(angle);
		float s = std::sinf(angle);
		m_mat[0][0] = c;  m_mat[0][1] = s;
		m_mat[1][0] = -s; m_mat[1][1] = c;
	}

	void SetRotationYawPitchRoll(float yaw, float pitch, float roll)
	{
		Matrix4x4 ry, rx, rz;
		ry.SetRotationY(yaw);
		rx.SetRotationX(pitch);
		rz.SetRotationZ(roll);

		*this = ry;
		*this *= rx;
		*this *= rz;
	}

	void operator*=(const Matrix4x4& rhs)
	{
		Matrix4x4 out;
		for (int i = 0; i < 4; ++i)
		{
			for (int j = 0; j < 4; ++j)
			{
				float sum = 0.0f;
				for (int k = 0; k < 4; ++k)
				{
					sum += m_mat[i][k] * rhs.m_mat[k][j];
				}
				out.m_mat[i][j] = sum;
			}
		}
		::memcpy(m_mat, out.m_mat, sizeof(m_mat));
	}

	void setOrthoLH(float width, float height, float z_near, float z_far) {
		SetIdentity();
		m_mat[0][0] = 2.0f / width;
		m_mat[1][1] = 2.0f / height;
		m_mat[2][2] = 1.0f / (z_far - z_near);
		m_mat[3][2] = -z_near / (z_far - z_near);
	}
	~Matrix4x4() {

	}

public:
	float m_mat[4][4] = {};
};