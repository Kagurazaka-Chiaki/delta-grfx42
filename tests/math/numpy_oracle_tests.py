import math
import subprocess
import sys

import numpy as np


def parse_dump(executable):
    completed = subprocess.run([executable], check=True, capture_output=True, text=True)
    values = {}
    for line in completed.stdout.splitlines():
        parts = line.split()
        if not parts:
            continue
        values[parts[0]] = np.array([float(part) for part in parts[1:]], dtype=np.float64)
    return values


def assert_close(name, actual, expected, rtol=1.0e-10, atol=1.0e-12):
    if not np.allclose(actual, expected, rtol=rtol, atol=atol):
        diff = np.max(np.abs(actual - expected))
        raise AssertionError(f"{name} mismatch: max_abs_diff={diff}\nactual={actual}\nexpected={expected}")


def normalized(value):
    scale = np.max(np.abs(value))
    if scale == 0.0:
        return np.zeros_like(value)
    scaled = value / scale
    length = scale * math.sqrt(float(np.dot(scaled, scaled)))
    if length == 0.0:
        return np.zeros_like(value)
    return value / length


def quat_from_axis_angle(axis, radians):
    axis = normalized(axis)
    half = radians * 0.5
    sin_half = math.sin(half)
    return np.array([math.cos(half), axis[0] * sin_half, axis[1] * sin_half, axis[2] * sin_half], dtype=np.float64)


def quat_mul(lhs, rhs):
    w0, x0, y0, z0 = lhs
    w1, x1, y1, z1 = rhs
    return np.array(
        [
            w0 * w1 - x0 * x1 - y0 * y1 - z0 * z1,
            w0 * x1 + x0 * w1 + y0 * z1 - z0 * y1,
            w0 * y1 - x0 * z1 + y0 * w1 + z0 * x1,
            w0 * z1 + x0 * y1 - y0 * x1 + z0 * w1,
        ],
        dtype=np.float64,
    )


def quat_inverse(value):
    conjugate = np.array([value[0], -value[1], -value[2], -value[3]], dtype=np.float64)
    return conjugate / np.dot(value, value)


def quat_to_mat3(quat):
    quat = normalized(quat)
    w, x, y, z = quat
    return np.array(
        [
            [1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y - w * z), 2.0 * (x * z + w * y)],
            [2.0 * (x * y + w * z), 1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z - w * x)],
            [2.0 * (x * z - w * y), 2.0 * (y * z + w * x), 1.0 - 2.0 * (x * x + y * y)],
        ],
        dtype=np.float64,
    )


def so3_exp(omega):
    theta_squared = np.dot(omega, omega)
    theta = math.sqrt(theta_squared)
    half_theta = theta * 0.5
    if theta_squared <= 1.0e-12:
        real = 1.0 - theta_squared / 8.0 + theta_squared * theta_squared / 384.0
        scale = 0.5 - theta_squared / 48.0 + theta_squared * theta_squared / 3840.0
    else:
        real = math.cos(half_theta)
        scale = math.sin(half_theta) / theta
    return np.array([real, omega[0] * scale, omega[1] * scale, omega[2] * scale], dtype=np.float64)


def hat(vector):
    return np.array(
        [
            [0.0, -vector[2], vector[1]],
            [vector[2], 0.0, -vector[0]],
            [-vector[1], vector[0], 0.0],
        ],
        dtype=np.float64,
    )


def so3_left_jacobian(omega):
    theta_squared = np.dot(omega, omega)
    omega_hat = hat(omega)
    omega_hat2 = omega_hat @ omega_hat
    if theta_squared <= 1.0e-12:
        a = 0.5 - theta_squared / 24.0 + theta_squared * theta_squared / 720.0
        b = 1.0 / 6.0 - theta_squared / 120.0 + theta_squared * theta_squared / 5040.0
    else:
        theta = math.sqrt(theta_squared)
        a = (1.0 - math.cos(theta)) / theta_squared
        b = (theta - math.sin(theta)) / (theta_squared * theta)
    return np.eye(3) + a * omega_hat + b * omega_hat2


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: numpy_oracle_tests.py <oracle_dump_executable>")

    values = parse_dump(sys.argv[1])

    vec_a = np.array([1.25, -2.0, 3.5], dtype=np.float64)
    vec_b = np.array([-4.0, 0.5, 2.0], dtype=np.float64)
    matrix = np.array([[2.0, -1.0, 0.5], [0.0, 3.0, -2.0], [-1.0, 4.0, 1.0]], dtype=np.float64)
    matrix_rhs = np.array([[1.5, 0.0, 2.0], [0.5, 2.0, 0.0], [0.0, 1.0, 1.0]], dtype=np.float64)

    assert_close("scalar_radians", values["scalar_radians"], np.array([math.radians(135.0)]))
    assert_close("scalar_degrees", values["scalar_degrees"], np.array([math.degrees(1.25)]))
    assert_close("vector_dot", values["vector_dot"], np.array([np.dot(vec_a, vec_b)]))
    assert_close("vector_length", values["vector_length"], np.array([np.linalg.norm(vec_a)]))
    assert_close("vector_cross", values["vector_cross"], np.cross(vec_a, vec_b))
    assert_close("vector_normalized", values["vector_normalized"], normalized(vec_a))
    assert_close("vector_stable_normalized_large", values["vector_stable_normalized_large"], normalized(np.array([1.0e200, -1.0e200, 1.0e200], dtype=np.float64)))
    assert_close("vector_stable_length_large", values["vector_stable_length_large"], np.array([math.sqrt(3.0) * 1.0e200]))
    assert_close("vector_stable_length_tiny", values["vector_stable_length_tiny"], np.array([math.sqrt(3.0) * 1.0e-200]))

    assert_close("matrix_det", values["matrix_det"], np.array([np.linalg.det(matrix)]))
    assert_close("matrix_product", values["matrix_product"].reshape(3, 3), matrix @ matrix_rhs)
    assert_close("matrix_stable_frobenius_large", values["matrix_stable_frobenius_large"], np.array([math.sqrt(285.0) * 1.0e200]))
    assert_close("matrix_inverse", values["matrix_inverse"].reshape(3, 3), np.linalg.inv(matrix))

    complex_value = 3.0 - 4.0j
    assert_close("complex_conjugate_product", values["complex_conjugate_product"], np.array([(complex_value * complex_value.conjugate()).real, 0.0]))
    assert_close("complex_modulus", values["complex_modulus"], np.array([abs(complex_value)]))
    assert_close("complex_normalized", values["complex_normalized"], np.array([(complex_value / abs(complex_value)).real, (complex_value / abs(complex_value)).imag]))
    assert_close("complex_stable_modulus_large", values["complex_stable_modulus_large"], np.array([5.0e200]))

    quat = quat_from_axis_angle(np.array([1.0, 2.0, -1.0], dtype=np.float64), 0.73)
    quat_matrix = quat_to_mat3(quat)
    assert_close("quat_inverse_product", values["quat_inverse_product"], quat_mul(quat, quat_inverse(quat)))
    assert_close("quat_rotated", values["quat_rotated"], quat_matrix @ vec_a)
    assert_close("quat_matrix", values["quat_matrix"].reshape(3, 3), quat_matrix)
    assert_close("quat_stable_length_large", values["quat_stable_length_large"], np.array([math.sqrt(30.0) * 1.0e200]))

    so3_tangent = np.array([0.3, -0.2, 0.4], dtype=np.float64)
    so3_matrix = quat_to_mat3(so3_exp(so3_tangent))
    assert_close("so3_log", values["so3_log"], so3_tangent)
    assert_close("so3_matrix", values["so3_matrix"].reshape(3, 3), so3_matrix)

    se3_tangent = np.array([0.1, -0.2, 0.3, 2.0, -1.0, 0.5], dtype=np.float64)
    se3_rotation = quat_to_mat3(so3_exp(se3_tangent[:3]))
    se3_translation = so3_left_jacobian(se3_tangent[:3]) @ se3_tangent[3:]
    se3_matrix = np.eye(4)
    se3_matrix[:3, :3] = se3_rotation
    se3_matrix[:3, 3] = se3_translation
    assert_close("se3_log", values["se3_log"], se3_tangent, rtol=1.0e-9, atol=1.0e-10)
    assert_close("se3_matrix", values["se3_matrix"].reshape(4, 4), se3_matrix)
    assert_close("se3_point", values["se3_point"], se3_rotation @ vec_a + se3_translation)
    assert_close("se3_vector", values["se3_vector"], se3_rotation @ vec_a)

    svd_matrix = np.array([[3.0, 1.0, -2.0], [0.5, -4.0, 2.0], [-1.0, 0.25, 5.0]], dtype=np.float64)
    svd_singular_values = np.linalg.svd(svd_matrix, compute_uv=False)
    assert_close("svd_singular_values", values["svd_singular_values"], svd_singular_values, rtol=1.0e-9, atol=1.0e-10)
    assert_close("svd_reconstruction", values["svd_reconstruction"].reshape(3, 3), svd_matrix, rtol=1.0e-9, atol=1.0e-10)
    assert_close("svd_u_orthogonality", values["svd_u_orthogonality"].reshape(3, 3), np.eye(3), rtol=1.0e-9, atol=1.0e-10)
    assert_close("svd_v_orthogonality", values["svd_v_orthogonality"].reshape(3, 3), np.eye(3), rtol=1.0e-9, atol=1.0e-10)

    polar_u, polar_s, polar_vt = np.linalg.svd(svd_matrix)
    polar_orthogonal = polar_u @ polar_vt
    polar_symmetric = polar_vt.T @ np.diag(polar_s) @ polar_vt
    assert_close("polar_orthogonal", values["polar_orthogonal"].reshape(3, 3), polar_orthogonal, rtol=1.0e-9, atol=1.0e-10)
    assert_close("polar_symmetric", values["polar_symmetric"].reshape(3, 3), polar_symmetric, rtol=1.0e-9, atol=1.0e-10)
    assert_close("polar_reconstruction", values["polar_reconstruction"].reshape(3, 3), svd_matrix, rtol=1.0e-9, atol=1.0e-10)


if __name__ == "__main__":
    main()
