#pragma once
#include "../Models/GymModels.h"
#include <algorithm>

// Sắp xếp chỉ số, giữ nguyên vị trí các dòng dữ liệu gốc.
class MemberIndex {
    GymList<int> order;
    void quickSort(const GymList<Member> &rows,int left,int right) {
        while (left < right) {
            int i=left, j=right;
            string pivot = rows[order[left+(right-left)/2]].getId();
            while (i<=j) {
                while (rows[order[i]].getId()<pivot) ++i;
                while (rows[order[j]].getId()>pivot) --j;
                if (i<=j) {
                    swap(order[i],order[j]);
                    ++i;
                    --j;
                }
            }
            // Đệ quy nửa nhỏ hơn để hạn chế độ sâu ngăn xếp.
            if (j-left < right-i) {
                quickSort(rows,left,j);
                left=i;
            } else {
                quickSort(rows,i,right);
                right=j;
            }
        }
    }
  public:
    void build(const GymList<Member> &rows) {
        order.clear();
        for (int i=0;i<rows.size();++i) order.push_back(i);
        quickSort(rows,0,order.size()-1);
    }
    int find(const GymList<Member> &rows,const string &id) const {
        int left=0, right=order.size()-1;
        while (left<=right) {
            int middle=left+(right-left)/2;
            int i=order[middle];
            if (rows[i].getId()==id) return i;
            if (rows[i].getId()<id) left=middle+1;
            else right=middle-1;
        }
        return -1;
    }
};
