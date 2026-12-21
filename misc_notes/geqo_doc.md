## Working of GEQO:

- Every Generator like GeneratorInArray3D, GeneratorInGroup3D, GeneratorGridShape3D are all inherited from **QueryGenerator3D**.
- The Generator's main function is `perform_generation()` which actually performs the point generation from the existing generators.
- The `perform_generation()` is called via `generator->perform_generation(instance);` in `_process_query()` function of `environment_query.h` file.
- The `environment_query.h` file has the class **EnvironmentQueryBase** which is used to inherit the main classes like:
**EnvironmentQuery3D** and **EnvironmentQuery2D**

#### The flow of requesting a query:
- `perform_generation()` is the main function that generates the points and it's called in the `_process_query()` function in `environment_query.h` file, which in turn is called in `_start_query()` and is then called in the `_request_query()`.

- The way to request an actual query when using the addon is to call the `request_query()` function from either **EnvironmentQuery3D** or **EnvironmentQuery2D**. The base **EnvironmentQueryBase** has a function called `_request_query()`. In either **EnvironmentQuery3D** or **EnvironmentQuery2D**, the function `request_query()` as mentioned before calls `_request_query()`, stores the result in a boolean and returns it.

#### How GeneratorComposite3D works:
- **GeneratorComposite3D** is also inherited from **QueryGenerator3D** thus it also has a `perform_generation()`.
- **GeneratorComposite3D** can contain multiple generators like **GeneratorGridShape3D**, **GeneratorInArray3D** and etc..
- The `perform_generation()` uses `get_children()` to get all the child generators and then if a valid generator exists then it pushes the generator into a vector i.e `std::vector<QueryGenerator3D*>` and connects to a signal called `generator_finished` where we pass a Callable. 
- This Callable already is set to the `_on_composite_generator_finished()` function in class's constructor.
- After the signal is connected, it starts calling `_on_composite_generator_finished()`.



