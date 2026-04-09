import linalg

arr_1 = linalg.array([[1,2,3,4,5],[6,7,8,9,10],[11,12,13,14,15]])
print(linalg.array_to_list(arr_1))
#Set entire first row to 0
linalg.array_set(arr_1,0,0) 
print(linalg.array_to_list(arr_1))
#Set first and second rows to 1 using a range as the index
linalg.array_set(arr_1, 0..2, 1) 
print(linalg.array_to_list(arr_1))
#Set first and second rows to 2 using a list as the index
linalg.array_set(arr_1, [0,1], 2) 
print(linalg.array_to_list(arr_1))
#Set position (0,0) back to 0 using a tuple as the index
linalg.array_set(arr_1, (0,0), 0) 
print(linalg.array_to_list(arr_1))
#Set every row in column 2 equal to 7 using tuple with unbounded range (0..,2)
linalg.array_set(arr_1, (0..,2), 7)
print(linalg.array_to_list(arr_1))
#Set (0,0), (1,1), (2,2) equal to -1 using paired lists
linalg.array_set(arr_1, ([0,1,2],[0,1,2]), -1) 
print(linalg.array_to_list(arr_1))
#Set (0,0), (1,1), (2,2) equal to (-2,1) using a list of tuples
linalg.array_set(arr_1, [(0,0),(1,1),(2,2)], (-2,1)) 
print(linalg.array_to_list(arr_1))
#Set every other value equal to 7 using a range with a step size of 2
arr_2 = linalg.array([1,2,3,4,5])
linalg.array_set(arr_2,0..:2,7)
print(linalg.array_to_list(arr_2))

#Test getting elements from an array
arr_3 = linalg.array([[1,2,3,4],[5,6,7,8],[9,10,11,12],[13,14,15,16]])
print(linalg.array_to_list(arr_3))
#Get the value at (1,1) - which should be 6
print(linalg.get(arr_3,(1,1)))
#Get the value in column number 1 in rows 0 and 1 (return column)
print(linalg.array_to_list(linalg.get(arr_3,([0,1],1))))
#Get the value in row number 1 and in columns 0 and 1 (return row)
print(linalg.array_to_list(linalg.get(arr_3,(1,[0,1]))))
#Get the value in row number 1 in columns from 2 to the end (return row)
print(linalg.array_to_list(linalg.get(arr_3,(1,2..))))
#Get the value in column number 1 and in rows 2 to the end (return column)
print(linalg.array_to_list(linalg.get(arr_3,(2..,1))))
#Get the value in columns 0 and 1 and in rows 2 to the end (return matrix)
print(linalg.array_to_list(linalg.get(arr_3,(2..,[0,1]))))
#Get the value in rows 0 and 1 in columns 2 to the end
print(linalg.array_to_list(linalg.get(arr_3,([0,1],2..))))
#Get the third row
print(linalg.array_to_list(linalg.get(arr_3,3)))
#Get the second and third row
print(linalg.array_to_list(linalg.get(arr_3,[2,3])))
#Get every other row
print(linalg.array_to_list(linalg.get(arr_3,0..:2)))

arr_4 = linalg.array([[0,1,-1],[-2,7,10],[5,15,-20]])
print(linalg.array_to_list(arr_4))
#Find everywhere that is less than 0, with a tolerance of 0.1
print(linalg.find(arr_4,0,"lt", 0.1))
#Find everywhere that is less than or equal to 0, with a tolerance of 0.1
print(linalg.find(arr_4,0,"le", 0.1))
#Find everywhere that is less than or equal to 0, with a tolerance of 2
print(linalg.find(arr_4,0,"le", 2))
#Find everywhere that is greater than 0, with a tolerance of 0.1
print(linalg.find(arr_4,0,"gt", 0.1))
#Find everywhere that is greater than or equal to 0 with a tolerance of 0.1
print(linalg.find(arr_4,0,"ge",0.1))
#Find everywhere that is equal to 0, with a tolerance of 0.1
print(linalg.find(arr_4,0,"eq",0.1))
#Find everywhere that is less than negative 2, with a tolerance of 0.1
print(linalg.find(arr_4,-2,"lt",0.1))
#Test on a 1D array, searching for less than complex number (0,1), with a tolerance of 0.1 and 2
arr_5 = linalg.array([0,1,-1])
print(linalg.find(arr_5,(0,1),"lt",0.1))
print(linalg.find(arr_5,(0,1),"lt",2))
print("Done")
