import linalg
import rotations

#Test adding two quaternions
quat_sum = rotations.quat_add((1,2,3,4), (2,3,4,5))
print(quat_sum)

#Test subtracting two quaternions
quat_diff = rotations.quat_subtract((2,3,4,5), (1,2,3,4))
print(quat_diff)

#Test computing the norm of a quaternion
quat_norm = rotations.quat_norm((1,1,1,1))
print(quat_norm)

#Test normalizing a quaternion
quat_normalized = rotations.quat_normalize((1,2,3,4))
print(quat_normalized)

#Test conjugating a quaternion
quat_conj = rotations.quat_conj((1,2,3,4))
print(quat_conj)

#Test composing two quaternions
quat_comped = rotations.quat_compose(rotations.quat_normalize((1,1,1,1)), rotations.quat_normalize((1,2,3,4)))
print(quat_comped)

#Test inverting the quaternion
quat_inverted = rotations.quat_inv((1,2,3,4))
print(quat_inverted)

#Create a vector
vector_1 = linalg.array([1,2,3])
C_1 = linalg.array([[1,0,0],[0,cos(0.785398163397),-sin(0.785398163397)],[0,sin(0.785398163397),cos(0.785398163397)]])
C_2 = linalg.array([[cos(0.785398163397),0,-sin(0.785398163397)],[0,1,0],[sin(0.785398163397),0,cos(0.785398163397)]])

#Test rotating a vector by a matrix
new_vector = rotations.rotate_vector(vector_1, C_1)
print(linalg.array_to_list(new_vector))

#Test rotating a vector by euler angles
new_vector = rotations.rotate_vector(vector_1, (1,2,0.5))
print(linalg.array_to_list(new_vector))

#Test rotating a vector by a quaternion
new_vector = rotations.rotate_vector(vector_1, (1,1,1,1))
print(linalg.array_to_list(new_vector))

#Test rotating a vector by axis_angle
new_vector = rotations.rotate_vector(vector_1, (0.7,(1,1,1)))
print(linalg.array_to_list(new_vector))

#Test converting matrix to euler angles
euler_angles = rotations.as_euler(C_1)
print(euler_angles)

#Test converting axis angle to euler angles
euler_angles = rotations.as_euler((0.7,(1,1,1)))
print(euler_angles)

#Test converting quaternion to euler angles
euler_angles = rotations.as_euler((1,1,1,1))
print(euler_angles)

#Test converting euler angles to quaternions
output_quat = rotations.as_quat((0.785,0.5,0.2))
print(output_quat)

#Test converting axis angle to quaternions
output_quat = rotations.as_quat((0.785,(1,1,1)))
print(output_quat)

#Test converting matrix to quaternion
output_quat = rotations.as_quat(C_1)
print(output_quat)

#Test converting euler angles to matrix
output_matrix = rotations.as_matrix((0.785,0.5,0.2))
print(linalg.array_to_list(output_matrix))

#Test converting axis angle to matrix
output_matrix = rotations.as_matrix((0.785,(1,1,1)))
print(linalg.array_to_list(output_matrix))

#Test converting quaternion to matrix
output_matrix = rotations.as_matrix((1,1,1,1))
print(linalg.array_to_list(output_matrix))

#Test converting quaternion to axis_angle
output_axis_angle = rotations.as_axisangle((1,1,1,1))
print(output_axis_angle)

#Test converting euler angles to axis_angle
output_axis_angle = rotations.as_axisangle((0.785,0.5,0.2))
print(output_axis_angle)

#Test converting matrix to axis_angle
output_axis_angle = rotations.as_axisangle(C_1)
print(output_axis_angle)

#Test composing two quaternions
output_quaternion = compose_rotations((1,1,1,1), (1,1,1,1))
print(output_quaternion)

#Test composing two matrices
output_matrix = compose_rotations(C_2,C_1)
print(linalg.array_to_list(output_matrix))

#Test composing an axis_angle with an euler angle
output_quaternion = compose_rotations((0.785,(1,1,1)), (0.785,0.5,0.2))
print(output_quaternion)

print("Done")
