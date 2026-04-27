import linalg

#Test array addition
arr_1 = linalg.array([[1,2],[3,4]])
print(linalg.array_to_list(arr_1))
arr_2 = linalg.add(arr_1, linalg.array([[4,5],[6,7]]))
print(linalg.array_to_list(arr_2))
print(linalg.add(5,3))
print(linalg.add((5,2),2))
arr_2 = linalg.add(arr_1, 5)
print(linalg.array_to_list(arr_2))
arr_2 = linalg.add((5,2),arr_1)
print(linalg.array_to_list(arr_2))

#Testing matrix subtraction
arr_3 = linalg.zeros((2,2))
arr_4 = linalg.array([[1,1],[1,1]])
#Subtracting zero should not change anything
print(linalg.array_to_list(linalg.subtract(arr_4,arr_3)))
linalg.array_set(arr_3,0,1)
#Subtracting one in the first row should set the first row to zero
print(linalg.array_to_list(linalg.subtract(arr_4,arr_3)))
print(linalg.subtract(5,3))
print(linalg.subtract((5,2),3))
arr_4 = linalg.subtract(arr_3,3)
print(linalg.array_to_list(arr_4))
arr_4 = linalg.subtract((2,1),arr_3)
print(linalg.array_to_list(arr_4))

#Testing matrix multiplication
arr_5 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(linalg.matmul(arr_5,arr_5)))
#Testing matrix multiplication of a 1D array with a 2D array
arr_6 = linalg.array([1,2,3])
print(linalg.array_to_list(linalg.matmul(arr_6,arr_5)))
print(linalg.array_to_list(linalg.matmul(arr_5,arr_6)))
#Testing matrix multiplication of a 1D array with another 1D array
print(linalg.array_to_list(linalg.matmul(arr_6,arr_6)))
arr_7 = linalg.array([[1,2,3]])
arr_8 = linalg.array([[4],[5],[6]])
#Testing row*column and column*row
print(linalg.array_to_list(linalg.matmul(arr_7,arr_8)))
print(linalg.array_to_list(linalg.matmul(arr_8,arr_7)))
#Testing an array with complex numbers
arr_9 = linalg.array([[(1,2), (2,3)],[(3,4),5]])
print(linalg.array_to_list(arr_9))
print(linalg.array_to_list(linalg.matmul(arr_9,linalg.array([[(1,1),(1,1)],[(1,1),(1,1)]]))))

#Test scaling an array
print(linalg.array_to_list(linalg.multiply(arr_5,3)))
#Scale by a complex value
print(linalg.array_to_list(linalg.multiply(arr_5,(3,1))))
print(linalg.array_to_list(linalg.multiply((3,1), arr_5)))

#Test division
print(linalg.array_to_list(linalg.divide(arr_5,3)))
#Divide by a complex value
print(linalg.array_to_list(linalg.divide(arr_5,(3,1))))
print(linalg.array_to_list(linalg.divide((3,1), arr_5)))
#Test dividing scalars, and divide by zero
print(linalg.divide((0,1),7))
print(linalg.divide((7,-1),0))

#Test sin
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.sin(arr_9)))
#Test scalars
print(linalg.sin((1,1)))
print(linalg.sin(0))
#Test cos
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.cos(arr_9)))
#Test scalars
print(linalg.cos((1,1)))
print(linalg.cos(0))
#Test tan
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.tan(arr_9)))
#Test scalars
print(linalg.tan((1,1)))
print(linalg.tan(0.707))

#Test arcsin
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arcsin(arr_9)))
#Test scalars
print(linalg.arcsin((1,1)))
print(linalg.arcsin(0))
#Test arccos
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arccos(arr_9)))
#Test scalars
print(linalg.arccos((1,1)))
print(linalg.arccos(0))
#Test arctan
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arctan(arr_9)))
#Test scalars
print(linalg.arctan((1,1)))
print(linalg.arctan(0.707))

#Test sinh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.sinh(arr_9)))
#Test scalars
print(linalg.sinh((1,1)))
print(linalg.sinh(0.707))
#Test cosh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.cosh(arr_9)))
#Test scalars
print(linalg.cosh((1,1)))
print(linalg.cosh(0.707))
#Test tanh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.tanh(arr_9)))
#Test scalars
print(linalg.tanh((1,1)))
print(linalg.tanh(0.707))

#Test arcsinh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arcsinh(arr_9)))
#Test scalars
print(linalg.arcsinh((1,1)))
print(linalg.arcsinh(0.707))
#Test arccosh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arccosh(arr_9)))
#Test scalars
print(linalg.arccosh((1,1)))
print(linalg.arccosh(0.707))
#Test arctanh
arr_9 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.arctanh(arr_9)))
#Test scalars
print(linalg.arctanh((1,1)))
print(linalg.arctanh(0.707))

#Test exp
arr_10 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.exp(arr_10)))
#Test exp with a provided base of 2
print(linalg.array_to_list(linalg.exp(arr_10,2)))

#Test log
arr_10 = linalg.array([[1,2],[0,(1,3)]])
print(linalg.array_to_list(linalg.log(arr_10)))
#Test log with a provided base of 2
print(linalg.array_to_list(linalg.log(arr_10,2)))

#Computing the dot product
arr_10 = linalg.array([(1,1),1,1])
arr_11 = linalg.array([2,2,2])
dot_value = linalg.dot(arr_10, arr_11, True)
print(dot_value)

#Computing the cross product
arr_12 = linalg.array([1,0,0])
arr_13 = linalg.array([0,1,0])
arr_14 = linalg.cross(arr_12,arr_13)
print(linalg.array_to_list(arr_14))

#The cross product of two vectors is orthogonal to both, and the dot product of orthogonal vectors is zero.
#Test that this is the case for two arbitrary arrays
arr_15 = linalg.array([(3,-2),(2,1),7])
arr_16 = linalg.array([13,-1,(-2,4)])
arr_17 = linalg.cross(arr_15,arr_16)
dot_value = linalg.dot(arr_15,arr_17)
print(linalg.array_to_list(arr_17))
print(dot_value)
#Test computing the dot value using the complex conjugate
dot_value = linalg.dot(arr_15,arr_17,True)
print(dot_value)
print("Done")
