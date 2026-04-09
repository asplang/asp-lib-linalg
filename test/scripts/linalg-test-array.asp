import linalg

#Test creating 1D and 2D arrays from a list
arr_1 = linalg.array([1,2,3,4])
arr_2 = linalg.array([[1,2],[3,4]])

#Test converting those arrays back to a list to print them
print(linalg.array_to_list(arr_1))
print(linalg.array_to_list(arr_2))

#Test creating arrays from ranges, and ranges in lists
arr_4 = linalg.array(0..5)
print(linalg.array_to_list(arr_4))
arr_5 = linalg.array([0..5])
print(linalg.array_to_list(arr_5))
arr_6 = linalg.array([ ..5, 5..10])
print(linalg.array_to_list(arr_6))
arr_7 = linalg.array([[1,2],0..4:3])
print(linalg.array_to_list(arr_7))

#Test creating an array with complex values
arr_8 = linalg.array([[(0,1),2],[3,4]])
print(linalg.array_to_list(arr_8))

#Test getting the shape of an array
print(linalg.shape(arr_4))
print(linalg.shape(arr_8))

#Test creating arrays using the zeros function
#Test creating an array of zeroes with a 1D shape
arr_9 = linalg.zeros((7,))
print(linalg.array_to_list(arr_9))
#Test creating an array of zeroes with a 2D shape
arr_10 = linalg.zeros((4,4))
print(linalg.array_to_list(arr_10))

#Testing array copy
arr_11 = linalg.array([1,2,3])
arr_12 = linalg.copy(arr_11)
print(linalg.array_to_list(arr_11))
print(linalg.array_to_list(arr_12))

#Testing reshape
arr_13 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(linalg.reshape(arr_13,-1)))
print(linalg.array_to_list(linalg.reshape(arr_13,9)))
print(linalg.array_to_list(linalg.reshape(arr_13,(1,9))))
print(linalg.array_to_list(linalg.reshape(arr_13,(9,1))))

#Testing vstack and hstack
arr_14 = linalg.array([[1,2],[3,4]])
arr_15 = linalg.array([[5,6],[7,8]])
print(linalg.array_to_list(linalg.vstack(arr_14,arr_15)))
print(linalg.array_to_list(linalg.hstack(arr_14,arr_15)))
print("Done")
