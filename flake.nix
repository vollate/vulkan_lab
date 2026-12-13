{
  description = "C++ Vulkan development environment for the tutorial";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      systems = [ "x86_64-linux" "aarch64-darwin" ];

      # MoltenVK 1.4.2's shader-cache serializer expects the SPIRV-Cross
      # layout from its ExternalRevisions/SPIRV-Cross_repo_revision file.
      fixMoltenVK = final: prev: {
        moltenvk =
          if prev.moltenvk.version != "1.4.2" then prev.moltenvk
          else prev.moltenvk.override {
            spirv-cross = prev.spirv-cross.overrideAttrs {
              version = "unstable-6c09849";
              src = final.fetchFromGitHub {
                owner = "KhronosGroup";
                repo = "SPIRV-Cross";
                rev = "6c09849fe88c48eaed08413aa022aaa136a3a057";
                hash = "sha256-HjAVP+yMeybM8VQQO3aKmuxpvjA03EGjKUPWVQKoRuc=";
              };
            };
          };
      };

      mkDevShell = pkgs:
        let
          isLinux = pkgs.stdenv.hostPlatform.isLinux;
          vulkanHostRun = pkgs.writeShellScriptBin "vulkan-host-run" ''
            # Arch's Vulkan ICDs and their dependencies live outside the Nix store.
            # Expose them only to the program being launched.
            if [ -e /etc/arch-release ]; then
              export LD_LIBRARY_PATH="/usr/lib''${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
            fi
            exec "$@"
          '';
        in pkgs.mkShell {
        # mkShell's stdenv provides the C and C++ compilers.
        nativeBuildInputs = with pkgs; [
          cmake ninja pkg-config vulkan-tools shaderc glslang spirv-tools
        ] ++ pkgs.lib.optionals isLinux [ vulkanHostRun ];
        # On Darwin, nixpkgs' Vulkan loader already discovers MoltenVK.
        buildInputs = with pkgs; [
          vulkan-headers vulkan-loader glfw glm stb tinyobjloader
        ];

        # Extend layer discovery; keep the host's ICDs and GPU selection intact.
        shellHook = ''
          export VK_ADD_LAYER_PATH="${pkgs.vulkan-validation-layers}/share/vulkan/explicit_layer.d''${VK_ADD_LAYER_PATH:+:$VK_ADD_LAYER_PATH}"
        '' + pkgs.lib.optionalString isLinux ''
          export VULKAN_LAB_RUN_LAUNCHER="${vulkanHostRun}/bin/vulkan-host-run"
        '';
      };
    in {
      devShells = nixpkgs.lib.genAttrs systems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in {
          default = mkDevShell (if pkgs.stdenv.hostPlatform.isDarwin then pkgs.extend fixMoltenVK else pkgs);
        });
    };
}
