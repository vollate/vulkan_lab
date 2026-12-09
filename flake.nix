{
  description = "C++ Vulkan development environment for the tutorial";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
    in {
      devShells.x86_64-linux.default = pkgs.mkShell {
        # mkShell's stdenv provides the C and C++ compilers.
        nativeBuildInputs = with pkgs; [
          cmake ninja pkg-config vulkan-tools shaderc glslang spirv-tools
        ];
        buildInputs = with pkgs; [
          vulkan-headers vulkan-loader glfw glm stb tinyobjloader
        ];

        # Extend layer discovery; keep the host's ICDs and GPU selection intact.
        shellHook = ''
          export VK_ADD_LAYER_PATH="${pkgs.vulkan-validation-layers}/share/vulkan/explicit_layer.d''${VK_ADD_LAYER_PATH:+:$VK_ADD_LAYER_PATH}"
        '';
      };
    };
}
