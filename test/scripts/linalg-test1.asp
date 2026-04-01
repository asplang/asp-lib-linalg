import linalg


arr_1 = linalg.array([1,2,3,4])

arr_2 = linalg.array([[1,2],[3,4]])

print(arr_1)
print(arr_2)
print(linalg.array_to_list(arr_1))
print(linalg.array_to_list(arr_2))
arr_3 = linalg.add_array(arr_2, linalg.array([[4,5],[6,7]]))
print(arr_3)
print(linalg.array_to_list(arr_3))

print("Range arrays!")
arr_4 = linalg.array(0..5)
print(linalg.array_to_list(arr_4))
arr_5 = linalg.array([0..5])
print(linalg.array_to_list(arr_5))
arr_6 = linalg.array([ ..5, 5..10])
print(linalg.array_to_list(arr_6))
arr_7 = linalg.array([[1,2],0..4:3])
print(linalg.array_to_list(arr_7))


print("Setting array values!!!")
arr_8 = linalg.array([[1,2,3,4,5],[6,7,8,9,10],[11,12,13,14,15]])
print(linalg.array_to_list(arr_8))

print("Set entire first row to 0")
linalg.array_set(arr_8,0,0) 
print(linalg.array_to_list(arr_8))

print("Set first and second rows to 1 using a range")
linalg.array_set(arr_8, 0..2, 1) 
print(linalg.array_to_list(arr_8))

print("Set first and second rows to 2 using a list")
linalg.array_set(arr_8, [0,1], 2) 
print(linalg.array_to_list(arr_8))

print("Set position (0,0) back to 0 using a tuple.")
linalg.array_set(arr_8, (0,0), 0) 
print(linalg.array_to_list(arr_8))

print("Set every row in column 2 equal to 7 using (0..,2)")
linalg.array_set(arr_8, (0..,2), 7) 
print(linalg.array_to_list(arr_8))

print("Set (0,0), (1,1), (2,2) equal to -1 using paired lists.")
linalg.array_set(arr_8, ([0,1,2],[0,1,2]), -1) 
print(linalg.array_to_list(arr_8))

print("Set (0,0), (1,1), (2,2) equal to -2 using a list of tuples")
linalg.array_set(arr_8, [(0,0),(1,1),(2,2)], -2) 
print(linalg.array_to_list(arr_8))

arr_9 = linalg.array([1,2,3,4,5])
linalg.array_set(arr_9,0..:2,7)
print(linalg.array_to_list(arr_9))


print("Test getting the shape of an array!!")
print(linalg.shape(arr_8))
print(linalg.shape(arr_9))

print("Test creating an array of zeroes with a 1D shape")
arr_10 = linalg.zeroes((7,))
print(linalg.array_to_list(arr_10))

print("Test creating an array of zeroes with a 2D shape")
arr_11 = linalg.zeroes((4,4))
print(linalg.array_to_list(arr_11))


print("Testing matrix subtraction")
arr_12 = linalg.zeroes((2,2))
arr_13 = linalg.array([[1,1],[1,1]])
print(linalg.array_to_list(linalg.subtract_array(arr_12,arr_13)))

print("Testing matrix multiplication")
arr_14 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(linalg.matmul(arr_14,arr_14)))

arr_15 = linalg.array([1,2,3])
print(linalg.array_to_list(linalg.matmul(arr_15,arr_14)))
print(linalg.array_to_list(linalg.matmul(arr_14,arr_15)))

print("Scaling array 14")
print(linalg.array_to_list(arr_14))
print(linalg.array_to_list(linalg.scale(arr_14,3)))

print("Computing norms")
arr_16 = linalg.array([[1],[1],[1]])
print(linalg.array_to_list(arr_16))
print(linalg.norm(arr_16))
arr_17 = linalg.array([[1.73205,0,0],[0,1.73205,0],[0,0,1.73205]])
print(linalg.array_to_list(arr_17))
print(linalg.norm(arr_17))

print("Computing trace!")
print(linalg.trace(arr_17))

print("Testing transpose of arrays")
arr_18 = linalg.array([1,2,3,4])
print(linalg.array_to_list(arr_18))
print(linalg.array_to_list(linalg.transpose(arr_18)))
arr_19 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(arr_19))
print(linalg.array_to_list(linalg.transpose(arr_19)))

print("Testing an array with complex numbers!!!")
arr_20 = linalg.array([[(1,2), (2,3)],[(3,4),5]])
print(linalg.array_to_list(arr_20))
print(linalg.array_to_list(linalg.matmul(arr_20,linalg.array([[(1,1),(1,1)],[(1,1),(1,1)]]))))

print("Testing getting the row echelon form of a matrix!!!")
arr_21 = linalg.array([[1,0,3,7,23],[4,5,15,12,1],[8,10,31,22,0],[2,1,12,5,4],[3,7.1,4,0,8]])
row_echelon_result = linalg.row_echelon_form(arr_21)
print(row_echelon_result[1])
print(linalg.array_to_list(row_echelon_result[0]))

print("Testing solution to linear equation!!!")
arr_22 = linalg.array([[1, -3, 1],[3, -4, 1],[0, 2, -1]])
#arr_22 = linalg.array([[1, -3, 1],[3, -4, 1],[3, -4, 1]])
arr_23 = linalg.array([[2],[0],[1]])
print(linalg.array_to_list(linalg.solve_linear(arr_22, arr_23)))

print("Computing the dot product")
arr_24 = linalg.array([(1,1),1,1])
arr_25 = linalg.array([2,2,2])
dot_value = linalg.dot(arr_24, arr_25)
print(dot_value)

print("Computing the cross product")
arr_26 = linalg.array([1,0,0])
arr_27 = linalg.array([0,1,0])
arr_28 = linalg.cross(arr_26,arr_27)
print(linalg.array_to_list(arr_28))

print("Testing array copy")
arr_29 = linalg.array([1,2,3])
arr_30 = linalg.copy(arr_29)
print(linalg.array_to_list(arr_29))
print(linalg.array_to_list(arr_30))

print("Testing reshape")
arr_31 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(linalg.reshape(arr_31,-1)))
print(linalg.array_to_list(linalg.reshape(arr_31,9)))
print(linalg.array_to_list(linalg.reshape(arr_31,(1,9))))
print(linalg.array_to_list(linalg.reshape(arr_31,(9,1))))

print("Searching array for conditions met")
arr_32 = linalg.array([[0,1,-1],[-2,7,10],[5,15,-20]])
print(linalg.find(arr_32,0,"lt", 0.1))
print(linalg.find(arr_32,0,"le", 0.1))
print(linalg.find(arr_32,0,"gt", 0.1))
print(linalg.find(arr_32,0,"ge",0.1))
print(linalg.find(arr_32,0,"eq",0.1))
print(linalg.find(arr_32,-2,"lt",0.1))
print("On a 1D array")
arr_33 = linalg.array([0,1,-1])
print(linalg.find(arr_33,(0,1),"lt",2))


arr_34 = linalg.array([[1,2,3,4],[5,6,7,8],[9,10,11,12],[13,14,15,16]])
print("Getting elements from an array!!")
print(linalg.array_to_list(arr_34))
print(linalg.get(arr_34,(1,1)))
print(linalg.array_to_list(linalg.get(arr_34,([0,1],1))))
print(linalg.array_to_list(linalg.get(arr_34,(1,[0,1]))))
print(linalg.array_to_list(linalg.get(arr_34,(1,2..))))
print(linalg.array_to_list(linalg.get(arr_34,(2..,1))))
print(linalg.array_to_list(linalg.get(arr_34,(2..,[0,1]))))
print(linalg.array_to_list(linalg.get(arr_34,([0,1],2..))))
print(linalg.array_to_list(linalg.get(arr_34,3)))
print(linalg.array_to_list(linalg.get(arr_34,[2,3])))
print(linalg.array_to_list(linalg.get(arr_34,0..:2)))

arr_35 = linalg.array([[1,2],[3,4]])
arr_36 = linalg.array([[5,6],[7,8]])
print("Trying vstack and hstack")
print(linalg.array_to_list(linalg.vstack(arr_35,arr_36)))
print(linalg.array_to_list(linalg.hstack(arr_35,arr_36)))

print("Doing QR factorization!")
arr_35 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
the_factors = linalg.qr_factorization(arr_35)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

arr_35 = linalg.array([[1,2],[4,5],[7,8]])
the_factors = linalg.qr_factorization(arr_35)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

arr_35 = linalg.array([[1,2,3],[4,5,6]])
the_factors = linalg.qr_factorization(arr_35)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

arr_35 = linalg.array([[1,2,0],[4,5,0],[7,8,0]])
the_factors = linalg.qr_factorization(arr_35)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

arr_35 = linalg.array([[1,2,3],[4,5,6],[7,7,-3]])
the_factors = linalg.qr_factorization(arr_35)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

print("Testing computing eigenvalues!!!")
arr_35 = linalg.array([[30,-18,5],[15,9,-5],[9,-27,24]])
eigen_stuff = linalg.eig(arr_35)
print(eigen_stuff[0])
print(linalg.array_to_list(eigen_stuff[1]))

print("Testing matrix inverse!")
arr_35 = linalg.array([[1,2,3],[4,5,6],[7,8,10]])
arr_inv = linalg.inv(arr_35)
if arr_inv is None:
    print("Could not compute inverse!")
else:
    print(linalg.array_to_list(arr_inv))

print("Testing least squares solutions!")
arr_35 = linalg.array([[(1,2),2,3],[(4,2),5,6],[7,8,10],[11,13,-2],[2,0,5],[123,456,0]])
arr_36 = linalg.array([[1],[2],[21],[19],[5],[128]])

arr_37 = linalg.solve_lstsq(arr_35,arr_36)
print(linalg.array_to_list(arr_37))
arr_35 = linalg.array([[0,0,0],[0,0,0],[0,0,0],[0,0,0],[0,0,0],[0,0,0]])
arr_36 = linalg.array([[1],[2],[21],[19],[5],[128]])

arr_37 = linalg.solve_lstsq(arr_35,arr_36)
print(linalg.array_to_list(arr_37))

print("Testing SVD!!!!!!!!!!!!!!!")
arr_37 = linalg.array([[1,2,3],[4,5,6],[7,8,10]])
my_svd_vals = linalg.svd(arr_37)
print("Computed SVD")
print(linalg.array_to_list(my_svd_vals[0]))
print(linalg.array_to_list(my_svd_vals[1]))
print(linalg.array_to_list(my_svd_vals[2]))
print("Done")
