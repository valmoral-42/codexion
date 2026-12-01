/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 18:48:23 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/01 19:08:46 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	ft_atoi(const char *str)
{
	int		num;
	int		digit;
	size_t	i;

	num = 0;
	i = 0;
	while ((str[i] >= 9 && str[i] <= 13) || str[i] == ' ')
		i++;
	if (str[i] == '-')
		return (-1);
	if (str[i] == '+')
		i++;
	if (str[i] < '0' || str[i] > '9')
		return (-1);
	while (str[i] >= '0' && str[i] <= '9')
	{
		digit = str[i] - '0';
		if (num > (2147483647 - digit) / 10)
			return (-1);
		num = num * 10 + digit;
		i++;
	}
	if (str[i])
		return (-1);
	return (num);
}

static int	validate_params(t_params *params)
{
	if (params->number_of_coders <= 0)
		printf("Error: invalid number_of_coders\n");
	if (params->time_to_burnout <= 0)
		printf("Error: invalid time_to_burnout\n");
	if (params->time_to_compile <= 0)
		printf("Error: invalid time_to_compile\n");
	if (params->time_to_debug <= 0)
		printf("Error: invalid time_to_debug\n");
	if (params->time_to_refactor <= 0)
		printf("Error: invalid time_to_refactor\n");
	if (params->number_of_compiles_required <= 0)
		printf("Error: invalid number_of_compiles_required\n");
	if (params->dongle_cooldown < 0)
		printf("Error: invalid dongle_cooldown\n");
	if ((params->number_of_coders <= 0) || (params->time_to_burnout <= 0)
		|| (params->time_to_compile <= 0) || (params->time_to_debug <= 0)
		|| (params->time_to_refactor <= 0)
		|| (params->number_of_compiles_required <= 0)
		|| (params->dongle_cooldown < 0))
		return (1);
	return (0);
}

int	parse_params(t_params *params, char **argv)
{
	int	status;

	params->number_of_coders = ft_atoi(argv[1]);
	params->time_to_burnout = ft_atoi(argv[2]);
	params->time_to_compile = ft_atoi(argv[3]);
	params->time_to_debug = ft_atoi(argv[4]);
	params->time_to_refactor = ft_atoi(argv[5]);
	params->number_of_compiles_required = ft_atoi(argv[6]);
	params->dongle_cooldown = ft_atoi(argv[7]);
	status = validate_params(params);
	if (strcmp(argv[8], "edf") == 0)
		params->scheduler = EDF;
	else if (strcmp(argv[8], "fifo") == 0)
		params->scheduler = FIFO;
	else
		return (printf("Error: scheduler must be edf or fifo\n"), 1);
	return (status);
}
