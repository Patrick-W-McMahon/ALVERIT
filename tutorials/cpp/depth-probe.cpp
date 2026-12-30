#define main original_depth_example_main
#include "depth-baseline-v3.cpp"
#undef main
#include <array>

int main() {
    unsigned cases = 0;
    const auto fail = [](const char* label) { std::cerr << "FAIL " << label << '\n'; return 1; };
    const std::vector<EntityDepthInput> items{
        {"z", 0.0, 1.0, 2.0},
        {"a", 0.0, 1.0, 2.0},
        {"b", -1.0, 1.0, 1.0},
        {"c", 1.0, 1.0, 0.0}};
    std::array<int,4> order{0,1,2,3};
    const std::vector<EntityDepthInput> expected{items[2],items[1],items[0],items[3]};
    do {
        std::vector<EntityDepthInput> input;
        for(int i:order) input.push_back(items[static_cast<std::size_t>(i)]);
        std::vector<EntityDepthInput> out;
        std::string error;
        if(!SortBackToFront(input,&out,&error)||!error.empty()||!SameEntityList(out,expected))
            return fail("permutation");
        ++cases;
    } while(std::next_permutation(order.begin(),order.end()));

    std::vector<EntityDepthInput> full;
    for(std::size_t i=0;i<kMaxSortableEntities;++i) full.push_back({std::to_string(i),double(i),0.0,0.0});
    std::reverse(full.begin(),full.end());
    std::vector<EntityDepthInput> result;
    std::string error;
    if(!SortBackToFront(full,&result,&error)||result.size()!=kMaxSortableEntities) return fail("exact cap");
    for(std::size_t i=0;i<result.size();++i)if(result[i].id!=std::to_string(i))return fail("cap order");
    ++cases;
    auto alias=items;
    if(!SortBackToFront(alias,&alias,&error)||!SameEntityList(alias,expected))return fail("input/output owner alias");
    ++cases;
    const EntityDepthInput signedZeroA{"a",-0.0,0.0,-0.0},signedZeroB{"b",0.0,0.0,0.0};
    if(CompareDepth(signedZeroA,signedZeroB)!=DepthRelation::Tie) return fail("signed zeros tie");
    ++cases;
    const std::vector<EntityDepthInput> empty;
    if(!SortBackToFront(empty,&result,&error)||!result.empty())return fail("empty accepted");
    ++cases;
    const EntityDepthInput longest{std::string(kMaxIdBytes,'a'),0.0,0.0,0.0};
    if(!SortBackToFront({longest},&result,&error)||result.size()!=1||result[0].id!=longest.id) return fail("exact ID bound");
    ++cases;
    std::cout<<"TOTAL "<<cases<<"/29 (24 permutations + 5 boundaries)\n";
    return cases==29?0:1;
}
