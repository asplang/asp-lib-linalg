import linalg

#Test computing norms
arr_1 = linalg.array([[1],[1],[1]])
print(linalg.array_to_list(arr_1))
print(linalg.norm(arr_1))
arr_2 = linalg.array([[1.73205,0,0],[0,1.73205,0],[0,0,1.73205]])
print(linalg.array_to_list(arr_2))
print(linalg.norm(arr_2))

#Test computing trace
print(linalg.trace(arr_2))
#Compute trace with complex values
arr_2 = linalg.array([[(1,1),1,0],[2,(3,1),1],[1,1,2]])
print(linalg.trace(arr_2))

#Testing transpose of arrays
arr_3 = linalg.array([1,2,3,4])
print(linalg.array_to_list(arr_3))
print(linalg.array_to_list(linalg.transpose(arr_3)))
arr_4 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
print(linalg.array_to_list(arr_4))
print(linalg.array_to_list(linalg.transpose(arr_4)))

#Testing getting the row echelon form of a matrix
arr_5 = linalg.array([[1,0,3,7,23],[4,5,15,12,1],[8,10,31,22,0],[2,1,12,5,4],[3,7.1,4,0,8]])
row_echelon_result = linalg.row_echelon_form(arr_5)
print(row_echelon_result[1])
print(linalg.array_to_list(row_echelon_result[0]))
#Test row echelon with complex values
arr_5 = linalg.array([[(1,1),0,3,7,23],[4,5,(15,True),12,1],[8,10,31,(22,-3),0],[2,(1,1),12,5,4],[3,7.1,4,0,(8,2)]])
row_echelon_result = linalg.row_echelon_form(arr_5)
print(row_echelon_result[1])
print(linalg.array_to_list(row_echelon_result[0]))
#Test row echelon with needed row swap
arr_5 = linalg.array([[0,0,3,7,23],[4,5,15,12,1],[8,10,31,22,0],[2,1,12,5,4],[3,7.1,4,0,8]])
row_echelon_result = linalg.row_echelon_form(arr_5)
print(row_echelon_result[1])
print(linalg.array_to_list(row_echelon_result[0]))

#Testing solution to linear equation
arr_6 = linalg.array([[1, -3, 1],[3, -4, 1],[0, 2, -1]])
arr_7 = linalg.array([[2],[0],[1]])
print(linalg.array_to_list(linalg.solve_linear(arr_6, arr_7)))
#Test when the system is ill defined (rows of a are linearly dependent)
arr_6 = linalg.array([[1, -3, 1],[3, -4, 1],[1, -3, 1]])
arr_7 = linalg.array([[2],[0],[1]])
print(linalg.array_to_list(linalg.solve_linear(arr_6, arr_7)))
#Test when the system has complex values
arr_6 = linalg.array([[1, -3, 1],[3, -4, 1],[(1,1), (-3,-1), 1]])
arr_7 = linalg.array([[2],[0],[1]])
print(linalg.array_to_list(linalg.solve_linear(arr_6, arr_7)))

#Testing QR factorization
arr_8 = linalg.array([[1,2,3],[4,5,6],[7,8,9]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))
arr_8 = linalg.array([[1,2],[4,5],[7,8]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))
arr_8 = linalg.array([[1,2,3],[4,5,6]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))
arr_8 = linalg.array([[1,2,0],[4,5,0],[7,8,0]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))
arr_8 = linalg.array([[1,2,3],[4,5,6],[7,7,-3]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))
#Test QR with complex values
arr_8 = linalg.array([[(1,2),2,3],[(4,1),5,6],[7,7,(-3,-1)]])
the_factors = linalg.qr_factorization(arr_8)
print(linalg.array_to_list(the_factors[0]))
print(linalg.array_to_list(the_factors[1]))

#Testing computing eigenvalues and eigen vectors with a complex pair
arr_8 = linalg.array([[30,-18,5],[15,9,-5],[9,-27,24]])
eigen_stuff = linalg.eig(arr_8)
print(eigen_stuff[0])
print(linalg.array_to_list(eigen_stuff[1]))
#test on zero matrix
arr_8 = linalg.array([[0,0,0],[0,0,0],[0,0,0]])
eigen_stuff = linalg.eig(arr_8)
print(eigen_stuff[0])
print(linalg.array_to_list(eigen_stuff[1]))
#Test on another arbitrary matrix
arr_8 = linalg.array([[-10,3,7],[2,1,4],[6,15,-1]])
eigen_stuff = linalg.eig(arr_8)
print(eigen_stuff[0])
print(linalg.array_to_list(eigen_stuff[1]))
#Test on another arbitrary matrix with complex values
arr_8 = linalg.array([[70,(78,-4),(97,-6)],[(78,4),93,116],[(97,6),116,145]])
eigen_stuff = linalg.eig(arr_8)
print(eigen_stuff[0])
print(linalg.array_to_list(eigen_stuff[1]))

#Testing matrix inverse
arr_8 = linalg.array([[1,2,3],[4,5,6],[7,8,10]])
arr_inv = linalg.inv(arr_8)
if arr_inv is None:
    print("Could not compute inverse!")
else:
    print(linalg.array_to_list(arr_inv))
#Test when matrix is not invertible
arr_8 = linalg.array([[1,2,0],[4,5,0],[7,8,0]])
arr_inv = linalg.inv(arr_8)
if arr_inv is None:
    print("Inverse does not exist")
else:
    print(linalg.array_to_list(arr_inv))
#Test with complex values
arr_8 = linalg.array([[1,2,(-2,1)],[4,5,(1,0)],[7,8,0]])
arr_inv = linalg.inv(arr_8)
if arr_inv is None:
    print("Inverse does not exist")
else:
    print(linalg.array_to_list(arr_inv))

#Testing least squares solution
arr_8 = linalg.array([[(1,2),2,3],[(4,2),5,6],[7,8,10],[11,13,-2],[2,0,5],[123,456,0]])
arr_9 = linalg.array([[1],[2],[21],[19],[5],[128]])
arr_10 = linalg.solve_lstsq(arr_8,arr_9)
print(linalg.array_to_list(arr_10))
arr_8 = linalg.array([[0,0,0],[0,0,0],[0,0,0],[0,0,0],[0,0,0],[0,0,0]])
arr_9 = linalg.array([[1],[2],[21],[19],[5],[128]])
arr_10 = linalg.solve_lstsq(arr_8,arr_9)
print(linalg.array_to_list(arr_10))

#Testing Singular Value Decomposition
arr_10 = linalg.array([[1,2,3],[4,5,6],[7,8,10]])
my_svd_vals = linalg.svd(arr_10)
print(linalg.array_to_list(my_svd_vals[0]))
print(linalg.array_to_list(my_svd_vals[1]))
print(linalg.array_to_list(my_svd_vals[2]))
#Testing SVD with complex values
arr_10 = linalg.array([[(1,2),2,3],[4,5,6],[7,8,10]])
my_svd_vals = linalg.svd(arr_10)
print(linalg.array_to_list(my_svd_vals[0]))
print(linalg.array_to_list(my_svd_vals[1]))
print(linalg.array_to_list(my_svd_vals[2]))
print("Done")
